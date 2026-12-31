# Spécifications techniques — Phanelie Photo Core

**Statut :** spécification initiale — à valider avant implémentation  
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

La convention de variation relative de Phanélie doit être préservée :
\[
\Delta IL = -\Delta Ouverture + \Delta Vitesse + \Delta ISO - \Delta ND
\]
Les signes et les unités doivent être explicités dans l’API et confirmés par les tests de référence avant implémentation.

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

Avant de remplacer une fonction Dart existante, établir des tests de caractérisation à partir des tests et résultats de Phanélie.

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
