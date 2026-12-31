# Phanelie Photo Core

Moteur photographique natif partagé entre l’application Flutter **Phanélie** et le jeu Unreal Engine **PhanelieGame**.

## Objectif

Centraliser les calculs photographiques dans une bibliothèque C++ portable, testable et indépendante des interfaces. Le même noyau doit pouvoir être utilisé :

- depuis Dart/Flutter via une API C stable et Dart FFI ;
- depuis Unreal Engine via une API C++ native.

## État du projet

Le dépôt commence par la spécification et l’analyse comparative. Aucun code de production n’est encore présent.

- [Spécifications techniques](documentation/SPECIFICATIONS.md)
- [Comparaison avec Photivra](documentation/PHOTIVRA_COMPARISON.md)

## Socle technique visé

- C++17
- CMake
- API C++ et façade C ABI
- Linux, Windows et Android
- Tests automatisés des formules et des cas limites

## Principe de compatibilité

Les résultats du noyau devront préserver les conventions et comportements validés de l’application Phanélie, notamment ses pas d’exposition en tiers d’IL, ses valeurs physiques exactes distinctes des libellés arrondis, et ses conventions de capteurs.

## Licence

À définir avant toute diffusion de versions distribuées.
