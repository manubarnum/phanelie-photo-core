# Spécifications techniques — Phanelie Photo Core

**Statut :** lot 1 du module exposition implémenté ; arrondi groupé hors périmètre actuel
**Version :** 0.1.0
**Langue :** documentation de conception en français

## 1. Objectif

Phanelie Photo Core est un moteur de calcul photographique natif, indépendant de toute interface. Il doit fournir un socle commun à :

- l’application Flutter **Phanélie** ;
- le jeu **PhanelieGame**, développé avec Unreal Engine.

Les règles mathématiques et les conventions photographiques communes sont implémentées une seule fois dans le noyau C++. Les interfaces restent responsables de la présentation, des interactions et de la simulation visuelle.

## 2. Principes directeurs

1. **Fidélité à Phanélie :** les comportements déjà testés dans l’application constituent la référence fonctionnelle initiale.
2. **Valeurs physiques exactes :** les calculs utilisent les valeurs non arrondies ; les libellés commerciaux ne servent qu’à l’affichage.
3. **Portabilité :** aucune dépendance obligatoire à Flutter, Unreal ou à un système d’exploitation.
4. **API stables :** une API C++ pour Unreal et une façade C ABI stable pour Dart FFI.
5. **Testabilité :** chaque formule importante est couverte par des tests automatisés.
6. **Unités explicites :** les noms et la documentation précisent les unités ; les conversions sont faites aux frontières de l’API.

## 3. Socle technique

- Langage : C++17.
- Construction : CMake.
- Tests : framework C++ léger (choix à arrêter au démarrage de l’implémentation).
- API native : en-têtes publics C++ sous `include/phanelie/`.
- API interopérable : fonctions C sous `include/phanelie/c_api/`, sans types C++ exposés.
- Cibles : Linux, Windows et Android (ABI Android à préciser selon les architectures retenues).
- Pas de dépendance d’exécution obligatoire à Photivra.

## 4. Architecture envisagée

```text
phanelie-photo-core/
├── CMakeLists.txt
├── README.md
├── LICENSE
├── include/
│   └── phanelie/
│       ├── exposure.h
│       ├── optics.h
│       ├── depth_of_field.h
│       ├── sensors.h
│       ├── camera.h
│       ├── version.h
│       └── c_api/
├── src/
│   ├── exposure/
│   ├── optics/
│   ├── depth_of_field/
│   ├── sensors/
│   ├── camera/
│   └── c_api/
├── tests/
├── bindings/
│   ├── dart/
│   └── unreal/
└── documentation/
    ├── SPECIFICATIONS.md
    ├── PHOTIVRA_COMPARISON.md
    └── UNITS.md
```

Cette arborescence est une proposition de départ : elle pourra évoluer sans exposer les détails internes dans l’API publique.

## 5. Modules fonctionnels

### 5.1 Exposition

Le noyau doit prendre en charge les valeurs exactes d’ouverture, de durée d’exposition et de sensibilité ISO, les écarts en tiers d’IL, la compensation, les filtres ND et les limites configurables.

Compatibilité initiale avec les tables de Phanélie :

- ouverture : 25 positions ;
- vitesse : 52 positions ;
- ISO : 25 positions ;
- un index correspond à 1/3 IL ; trois index correspondent à 1 IL.

Valeurs exactes dérivées des index :

- ouverture : \(N = 2^{(i+3)/6}\) ;
- durée : \(t = 2^{(i-36)/3}\) secondes ;
- ISO : \(ISO = 100 \times 2^{i/3}\).

Les valeurs affichées peuvent être arrondies. Par exemple, la position de vitesse 15 correspond exactement à 1/128 s mais s’affiche 1/125 s ; la position 51 correspond exactement à 32 s mais s’affiche 30 s. De même, une ouverture exacte proche de 5,657 peut être affichée f/5,6.

Les tables numériques nominales du noyau conservent les valeurs Phanélie : nombres f nominaux, durées nominales en secondes et ISO nominaux. Elles sont exposées pour l’interopérabilité des tables, mais ne servent pas aux calculs physiques. Les libellés, notamment `1/125 s`, restent du ressort des interfaces. À l’index vitesse 15, la valeur nominale numérique est `1/125` seconde (`0,008 s`), tandis que la durée physique exacte est `1/128` seconde (`0,0078125 s`).

Les conversions exactes index → physique sont :

- ouverture : `2^((index + 3) / 6)` ;
- durée : `2^((index - 36) / 3)` secondes ;
- ISO : `100 × 2^(index / 3)`.

Les positions continues d’une mesure physique (par exemple des valeurs EXIF) sont calculées sans arrondi et sans bornage :

- ouverture : `6 × log2(f_number) - 3` ;
- durée : `36 + 3 × log2(shutter_time_seconds)` ;
- ISO : `3 × log2(iso_value / 100)`.

Les entrées physiques doivent être finies et strictement positives. La conversion vers les indices de table arrondit les positions au plus proche (demi-valeur éloignée de zéro), puis les borne aux limites configurées. Les positions continues restent utilisables hors des tables. `nearest_table_indices` borne les indices optiques aux limites configurées et remet toujours `nd_density_thirds` à zéro, car les valeurs physiques EXIF ne décrivent pas un filtre ND. Pour une photo réelle, `photo_delta_thirds` calcule le delta contre les indices proches et la correction hors table à partir des bornes physiques intégrées (0–24, 0–51, 0–24), indépendamment des limites configurées pour les réglages choisis.

La convention de variation relative de Phanélie doit être préservée. L’API manipule des deltas entiers en **tiers d’IL** :
\[
\Delta_{tiers} = -\Delta Ouverture_{tiers} + \Delta Vitesse_{tiers} + \Delta ISO_{tiers} - \Delta ND_{tiers}
\]
Le delta en IL/EV s’obtient ensuite par \(\Delta_{IL/EV}=\Delta_{tiers}/3\). Les signes et les unités sont explicités dans l’API et couverts par les tests de référence du lot 1.

Convention de référence pour les variations discrètes : chaque delta d’index est un nombre entier de tiers d’IL. Une augmentation de l’index d’ouverture correspond à un nombre f plus grand et réduit l’exposition ; une augmentation de l’index de vitesse correspond à une durée plus longue et augmente l’exposition ; une augmentation de l’index ISO augmente la sensibilité ; une augmentation de ND correspond à une atténuation plus forte et réduit l’exposition. Ainsi, `ΔOuverture`, `ΔVitesse`, `ΔISO` et `ΔND` sont des nombres de pas d’un tiers d’IL, avec les signes de la formule ci-dessus.

Cas numériques de référence pour la formule (les entrées sont des deltas d’index, donc des tiers d’IL ; le calcul divise leur somme signée par 3 pour obtenir le résultat en IL/EV) :

| ΔOuverture | ΔVitesse | ΔISO | ΔND | Calcul | ΔIL attendu |
|---:|---:|---:|---:|---|---:|
| 0 | 0 | 0 | 0 | 0 | 0 |
| +3 | 0 | 0 | 0 | −3/3 | −1 |
| 0 | +3 | 0 | 0 | +3/3 | +1 |
| 0 | 0 | +3 | 0 | +3/3 | +1 |
| 0 | 0 | 0 | +3 | −3/3 | −1 |
| +3 | +3 | 0 | 0 | −3/3 + 3/3 | 0 |
| +3 | +6 | +3 | +3 | −3/3 + 6/3 + 3/3 − 3/3 | +1 |

Ces exemples correspondent aux valeurs physiques exactes des tables : trois pas d’ouverture multiplient le nombre f par `√2` (l’index 0 donne exactement `√2`, et l’index 3 donne exactement `2`), trois pas de durée doublent le temps, et trois pas ISO doublent l’ISO. Trois pas ND supplémentaires ajoutent une atténuation de 1 IL. Les valeurs d’affichage arrondies ne participent pas à ces calculs. Ces cas sont couverts par les tests du lot 1.

Dans l’API, les écarts discrets sont retournés en tiers d’IL entiers. Les modes d’exposition de l’application ne sont pas confondus avec les automatismes de boîtier : `compensate_equivalence` représente uniquement le comportement Équivalence. En mode Libre, aucune compensation n’est automatique ; changer un réglage ou la densité ND ne fait que changer le delta calculé.

La compensation d’équivalence prend un réglage modifié, son nouvel index et un réglage verrouillé. Le troisième réglage compense exactement ; le verrouillé et le filtre ND restent inchangés. Une cible hors de la table est une erreur d’index. Une compensation qui dépasserait les limites retourne un statut de butée et ne fournit aucun résultat partiel.

Les densités ND sont des tiers d’IL et sont bornées par défaut à `0..45`. Les préréglages sont : aucun `0`, ND8 `9`, ND64 `18` et ND1000 `30`. Le filtre libre proposé par l’interface utilise `3..45` par pas de `3`, mais le noyau accepte toute densité entière dans ses limites. La compensation ND modifie la densité demandée et compense sur le réglage choisi : ouverture `−d`, vitesse ou ISO `+d`, où `d` est la variation ND en tiers. Le réglage par défaut est la vitesse, sauf si elle est verrouillée ; dans ce cas l’ouverture est choisie.

Les fonctions du lot 1 retournent un `ExposureStatus` explicite : succès, argument invalide, limites invalides, index hors limites ou butée de compensation. Les résultats sont `[[nodiscard]]` et les paramètres de sortie ne sont écrits qu’en cas de succès. Les limites Phanélie sont les valeurs par défaut ; les limites personnalisées peuvent restreindre les indices accessibles et le ND maximal. Le delta d’une photo réelle ne dépend pas de ces limites. Pour `relative_delta_thirds`, l’exposition courante est vérifiée contre les limites configurées ; la référence est vérifiée contre les mêmes limites optiques et un plafond ND de `max(45, nd_max_thirds)`.

La validation C++ rejette les états d’exposition invalides avant le calcul, même lorsque certains appels Dart de bas niveau ne vérifient pas eux-mêmes leurs index. Les grandeurs physiques doivent être positives et finies. Cette validation volontairement plus stricte évite de propager des états incohérents.

Les valeurs flottantes sont des `double` IEEE-754 binary64 sur les cibles prises en charge. La validation des entrées finies/positives inspecte leur représentation binaire ; elle ne repose pas sur `std::isfinite`. Les subnormaux positifs sont acceptés : leur logarithme est calculé par décomposition binaire et reste fini. Zéro, les valeurs négatives, NaN et les infinis sont rejetés. La garde reçoit la valeur par référence constante pour conserver l’inspection des bits sous les optimisations flottantes relâchées. Elle ne peut toutefois pas récupérer un NaN que le code appelant aurait déjà transformé ou éliminé en étant compilé avec `-ffast-math` ; les appelants doivent transmettre les objets binaires sans opérations flottantes supposant leur finitude.

Pour rapprocher les résultats de position des versions Dart sur toutes les plateformes, compiler le noyau sans optimisations flottantes relâchées : `-fno-fast-math` pour GCC/Clang, `/fp:precise` pour MSVC. Les bibliothèques mathématiques peuvent différer de quelques ULP près d’un demi-cran. Dart calcule `log2(x)` par `log(x)/ln(2)` ; les résultats proches d’une frontière d’arrondi peuvent donc choisir l’index adjacent selon la plateforme.

L’export de symboles C++ ne garantit pas une ABI C++ stable entre compilateurs, versions ou environnements. L’API C++ requiert un consommateur compatible avec le même ABI. Une future façade C séparée devra utiliser des types C à largeur fixe, des statuts explicites et des structures versionnées ou opaques ; elle ne fait pas partie du lot 1.

Les concepts de compensation photographique ne doivent pas être confondus avec les automatismes d’un boîtier. Les modes d’exposition de l’application (équivalence/libre) et les modes réflexes (priorité ouverture, priorité vitesse, manuel, ISO auto) doivent rester des notions distinctes.

### 5.2 Optique et profondeur de champ

Fonctions initiales :

- calcul de l’hyperfocale ;
- limites proche et lointaine de la zone de netteté ;
- profondeur de champ totale, devant et derrière le plan de mise au point ;
- grandissement macro ;
- ouverture effective et perte de lumière en macro.

Formule de l’hyperfocale :
\[
H = \frac{f^2}{N c} + f
\]

Pour les formules de profondeur de champ, les conventions de distance objet et de mise au point doivent être documentées et testées. La zone lointaine peut être infinie lorsque la distance de mise au point atteint ou dépasse l’hyperfocale.

En macro, conserver les extensions propres à Phanélie, notamment :
\[
PDC_{macro} \approx \frac{2 N c (1+m)}{m^2}
\]
\[
N_{eff} = N(1+m)
\]
\[
Perte_{IL} = 2\log_2(1+m)
\]
où \(m\) est le grandissement.

### 5.3 Capteurs

Le noyau doit distinguer :

- les dimensions physiques réelles du capteur ;
- le coefficient nominal utilisé par Phanélie pour les équivalences et le cercle de confusion.

Profils initiaux de Phanélie :

| Capteur | Dimensions (mm) | Coefficient nominal |
|---|---:|---:|
| Plein format | 36 × 24 | 1,0 |
| APS-C Nikon | 23,5 × 15,6 | 1,5 |
| APS-C Canon | 22,3 × 14,9 | 1,6 |
| Micro 4/3 | 17,3 × 13 | 2,0 |
| Un pouce | 13,2 × 8,8 | 2,7 |
| Smartphone (profil de référence) | 6,4 × 4,8 | 5,4 |

Fonctions attendues : focale équivalente, angles de champ horizontal/vertical/diagonal calculés à partir des dimensions réelles, cercle de confusion et coefficient calculé depuis les dimensions.

Le cercle de confusion de référence suit la convention actuelle :
\[
c = \frac{0,030}{coefficient}
\]

Les focales physiques des modules smartphone et leurs équivalences affichées doivent être représentées séparément.

### 5.4 Équipement photographique

Prévoir des structures de données pour les boîtiers, capteurs, objectifs et paramètres utiles aux calculs. Les profils d’équipement ne doivent pas être codés en dur dans les formules.

### 5.5 Balance des blancs et simulation

Ces modules sont prévus dans une phase ultérieure. Le noyau pourra fournir les calculs numériques (température de couleur, teinte, paramètres de bruit ou de rendu), mais la génération d’image et les effets temps réel relèvent des applications hôtes.

### 5.6 Évaluation photographique

Un système d’évaluation de la photo pourra être ajouté ultérieurement. Il ne doit pas être couplé aux calculs d’exposition et d’optique de la première version.

## 6. Unités et conventions

- Longueurs optiques internes : millimètres.
- Distances saisies par une interface en mètres : conversion explicite en millimètres à la frontière.
- Focales : millimètres.
- Durées : secondes.
- Ouverture : nombre f sans unité.
- ISO : valeur numérique.
- Angles : degrés dans l’API publique, sauf indication contraire.
- IL/EV : écarts exprimés en IL, avec granularité d’un tiers lorsque l’API utilise les index Phanélie.

Les types et noms d’arguments doivent rendre les unités visibles. Aucun mélange implicite entre mètres et millimètres.

## 7. Interfaces d’intégration

### 7.1 API C++

L’API C++ expose des types et fonctions documentés, sans dépendance à Unreal. Unreal pourra appeler le noyau depuis un module C++ du projet.

La cible d’intégration est **Unreal Engine 5.9**. Les toolchains de référence documentées par Epic pour cette version sont Clang 20.1.8 sous Linux, Android NDK r27c, et MSVC 14.38 au minimum (la version MSVC recommandée dans les notes 5.9 est plus récente). Vérifier aussi les SDK/compilateurs réellement sélectionnés par l’installation UE 5.9 : les valeurs ci-dessus ne garantissent pas à elles seules la compatibilité d’un binaire construit hors de cette toolchain. Voir les [notes de version UE 5.9](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes?application_version=5.9) et les [prérequis Linux UE 5.9](https://dev.epicgames.com/documentation/unreal-engine/linux-development-requirements-for-unreal-engine?lang=en-US).

L’export de symbole fourni par `export.h` ne stabilise pas l’ABI C++ entre toolchains. CMake génère un `export.h` propre à la plateforme et à la configuration ; il faut générer ou récupérer l’en-tête correspondant au binaire fourni, avec les en-têtes publics sous `include/`. Si les sources sont recompilées dans un module Unreal, choisir `FPSemantics = FPSemanticsMode.Precise` pour garder le comportement IEEE attendu par la validation et les calculs. Tenir compte des contraintes PCH d’Unreal quand cette directive change les options flottantes du module : fournir un PCH privé compatible lorsque nécessaire. `NoPCHs` est une solution de repli, déconseillée, et ne doit être envisagée que si un PCH privé ne convient pas.

Pour une bibliothèque partagée, fournir à Unreal les en-têtes installés, la bibliothèque d’import et la DLL correspondante sous Windows, ou le `.so` sous Linux/Android, puis rendre le binaire disponible à l’exécution. Sous Windows, compiler en Release avec `/MD` afin d’utiliser la CRT dynamique attendue. Sous Linux/Android, compiler le `.so` avec la toolchain Unreal de la plateforme cible afin d’éviter une dépendance à une version de glibc plus récente que celle disponible sur les appareils visés. Microsoft documente `/fp:fast` comme autorisant des réordonnancements et des transformations qui peuvent ignorer le comportement IEEE de NaN et des infinis ; ne pas l’utiliser pour compiler ce noyau. `/fp:precise` conserve le comportement spécifié pour les valeurs spéciales, mais ne promet pas une identité bit à bit entre bibliothèques mathématiques ou toolchains. Régler et vérifier explicitement les options de compilation de la cible qui compile le noyau ; ne pas déduire les options effectives du seul nom de configuration Unreal. Voir la documentation Microsoft sur [`/fp`](https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior). Pour une bibliothèque statique, fournir l’archive `.lib`/`.a`, les en-têtes et définir `PHANELIE_PHOTO_CORE_STATIC` sur la cible Unreal. La cible CMake installée propage déjà cette définition aux consommateurs CMake ; un futur `Build.cs` devra la définir explicitement. Aucun module Unreal n’est créé dans ce lot.

Après installation, un consommateur CMake utilise `find_package(PhaneliePhotoCore CONFIG REQUIRED)` et lie `Phanelie::PhotoCore`. Un exemple minimal est fourni dans `examples/installed-consumer/`.

### 7.2 API C ABI pour Dart FFI

La façade C doit :

- utiliser uniquement des types C interopérables ;
- exposer des fonctions versionnées et prévisibles ;
- éviter les exceptions C++ traversant l’ABI ;
- définir clairement la propriété et la durée de vie de toute mémoire ;
- retourner des codes d’erreur explicites ;
- rester stable autant que possible entre versions mineures.

Les bindings Dart sont maintenus séparément du cœur.

## 8. Tests et compatibilité

Les tests de caractérisation du lot 1 reprennent les formules, plages et cas numériques des tests Dart de Phanélie, sans dépendance d’exécution au dépôt Dart.

Priorités :

1. exposition et compensation ;
2. tables et valeurs exactes ;
3. capteurs et angles de champ ;
4. hyperfocale et profondeur de champ ;
5. macro ;
6. tests de limites, valeurs invalides et stabilité numérique.

Les tests du dépôt Phanélie ont été inspectés, mais ne sont pas encore exécutés dans le cadre de ce projet. Toute divergence devra être documentée et justifiée ; aucune correction silencieuse des conventions historiques.

## 9. Stratégie de versions

Suivre le versionnage sémantique :

- MAJOR : rupture de compatibilité de l’API ;
- MINOR : ajout rétrocompatible ;
- PATCH : correction rétrocompatible.

La version de l’API C doit être consultable à l’exécution.

## 10. Phasage proposé

- **Phase 0 — cadrage :** spécifications, conventions, tests de référence.
- **Phase 1 — socle :** CMake, bibliothèque, version, tests et CI.
- **Phase 2 — exposition :** tables, calculs, compensation, ND.
- **Phase 3 — optique :** capteurs, équivalences, angles de champ, profondeur de champ et macro.
- **Phase 4 — intégration :** façade C ABI et binding Dart FFI, intégration Unreal.
- **Phase 5 — extensions :** balance des blancs, simulation et fonctions complémentaires.

## 11. Hors périmètre initial

- interface graphique ;
- capture photo ou accès caméra ;
- rendu d’image complet ;
- dépendance obligatoire à Unreal, Flutter ou Photivra ;
- décodage de fichiers RAW ;
- profils exhaustifs de tous les appareils et objectifs du marché.

## 12. Consignes pour Codex

- Lire les spécifications et les tests de référence avant de coder.
- Ne pas réécrire les formules sans test démontrant la compatibilité.
- Ne pas utiliser les valeurs d’affichage arrondies dans les calculs.
- Ne pas introduire de dépendance externe sans justification.
- Fournir tests, documentation et exemples d’utilisation avec chaque module.
- Compiler et exécuter les tests après chaque étape.
- Ne jamais modifier le dépôt de l’application Phanélie dans le cadre du travail sur ce dépôt, sauf demande explicite.
