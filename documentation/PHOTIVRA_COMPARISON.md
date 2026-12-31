# Comparaison avec Photivra Engine

**But :** identifier les références utiles pour concevoir Phanelie Photo Core, sans créer de dépendance injustifiée.

## 1. Référence étudiée

Dépôt public : https://github.com/Photivra/engine  
Projet : package TypeScript `@photivra/engine`.

Photivra couvre un périmètre photographique large : exposition, modes de prise de vue, géométrie optique, profondeur de champ, capteurs, bruit, échantillonnage, diffraction, couleur, RAW et formation/développement de l’image.

Le projet constitue une référence de comparaison intéressante, mais son implémentation TypeScript et son environnement d’exécution ne correspondent pas directement au besoin d’une bibliothèque native C++ partagée entre Flutter/Android et Unreal.

## 2. Décision d’architecture

**Ne pas intégrer Photivra comme dépendance d’exécution du noyau C++ à ce stade.**

Utiliser le projet comme :

- référence scientifique et fonctionnelle ;
- source de comparaison des équations ;
- inspiration pour les cas limites et la structuration des domaines ;
- base de vérification indépendante lorsque les conventions sont équivalentes.

Une réévaluation pourra être faite si une version native ou une interface adaptée répond plus tard au besoin.

## 3. Comparaison des domaines

### Exposition

Photivra s’appuie notamment sur les grandeurs physiques et la relation :
\[
EV_{100}=\log_2\left(\frac{N^2}{t}\right)
\]

Phanélie utilise des index discrets en tiers d’IL pour ses tables d’ouverture, de vitesse et d’ISO. Les valeurs physiques exactes associées aux index sont :

- ouverture : \(N=2^{(i+3)/6}\) ;
- vitesse : \(t=2^{(i-36)/3}\) ;
- ISO : \(ISO=100\times2^{i/3}\).

**Décision :** conserver l’interface et les conventions d’index de Phanélie pour garantir la compatibilité, tout en pouvant exposer des fonctions physiques générales supplémentaires. Ne pas remplacer les valeurs exactes par les libellés arrondis.

### Modes d’exposition

Photivra propose une modélisation de modes photographiques et de résolution des paramètres automatiques.

Phanélie distingue le mode d’utilisation « équivalence » du mode « libre », et les comportements de type réflexe (priorité ouverture, priorité vitesse, manuel et ISO auto).

**Décision :** séparer dans l’architecture le calcul d’écart/compensation, le mode pédagogique d’interaction et la stratégie d’automatisation du boîtier. Ces notions ne sont pas interchangeables.

### Profondeur de champ

Les deux projets s’appuient sur les relations optiques usuelles, dont l’hyperfocale :
\[
H=\frac{f^2}{Nc}+f
\]

Phanélie ajoute des calculs macro, notamment profondeur de champ approximative, ouverture effective et perte de lumière selon le grandissement.

**Décision :** conserver ces extensions macro. Vérifier les hypothèses et unités de chaque fonction, en particulier à fort grandissement.

### Capteurs

Photivra déduit généralement le facteur de recadrage des dimensions physiques du capteur.

Phanélie utilise deux notions volontairement distinctes :
- dimensions réelles pour les angles de champ ;
- coefficient nominal (par exemple 1,5 pour APS-C Nikon, 1,6 pour APS-C Canon) pour certaines équivalences et le cercle de confusion.

**Décision :** conserver les deux propriétés. Ne pas remplacer automatiquement le coefficient nominal par un ratio diagonal calculé, car cela changerait les résultats historiques de Phanélie.

### Simulation et traitement d’image

Phanélie comprend des traitements logiciels et des simulations : flou d’arrière-plan, flou de mouvement, grain, exposition, balance des blancs, traitement RAW simplifié et développement.

PhanelieGame dispose d’une scène 3D, de profondeurs, de mouvements, de lumières et de matériaux. Unreal peut donc calculer ou rendre certains effets nativement.

**Décision :** partager les règles et paramètres photographiques, pas nécessairement les algorithmes de rendu d’image. Le jeu doit privilégier les systèmes natifs Unreal (profondeur de champ, motion blur, exposition/post-process, couleur et bruit) lorsque ceux-ci donnent un résultat cohérent et performant.

## 4. Bibliothèques complémentaires éventuelles

### Lensfun

Dépôt : https://github.com/lensfun/lensfun

Bibliothèque et base de profils destinées notamment aux corrections de distorsion, aberrations chromatiques et vignettage d’objectifs réels.

À envisager uniquement si Phanelie Photo Core doit appliquer des corrections optiques fondées sur des profils d’objectifs. Vérifier les obligations de licence (bibliothèque LGPL-3.0 ; données sous CC BY-SA 3.0 selon les éléments distribués).

### LibRaw

Dépôt : https://github.com/LibRaw/LibRaw

Bibliothèque de décodage de fichiers RAW réels. Elle ne remplace pas un modèle pédagogique de capteur, de bruit ou de formation d’image.

À envisager pour un éventuel outil d’import et d’analyse de fichiers RAW, pas comme dépendance du noyau initial.

## 5. Licences et réutilisation

Photivra est annoncé sous Apache License 2.0. Toute reprise de code doit respecter cette licence, conserver les avis requis et documenter les modifications. La comparaison d’équations et la réimplémentation indépendante ne doivent pas être confondues avec la copie de code.

Avant d’intégrer une bibliothèque tierce, examiner sa licence, celle de ses données et les conditions de redistribution sur chaque plateforme cible.

## 6. Conclusion

Phanelie Photo Core doit être une bibliothèque C++ autonome, centrée sur la compatibilité avec Phanélie et l’intégration avec Unreal. Photivra est une référence de validation et de comparaison, pas le socle technique à embarquer.

Les priorités de la première version restent l’exposition, les capteurs, l’optique et la profondeur de champ, avec des tests reproduisant les résultats existants de Phanélie.
