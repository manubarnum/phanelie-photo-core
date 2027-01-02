# Phanelie Photo Core

Moteur photographique natif partagé entre l’application Flutter **Phanélie** et le jeu Unreal Engine **PhanelieGame**.

## Objectif

Centraliser les calculs photographiques dans une bibliothèque C++ portable, testable et indépendante des interfaces. Le même noyau doit pouvoir être utilisé :

- depuis Dart/Flutter via une API C stable et Dart FFI ;
- depuis Unreal Engine via une API C++ native.

## État du projet

Le socle C++17 et le lot fondamental du module exposition sont en place : la bibliothèque expose les conversions, les écarts et les compensations d’exposition. L’arrondi groupé au pas d’un IL et les autres modules photographiques restent à implémenter.

- [Spécifications techniques](documentation/SPECIFICATIONS.md)
- [Unités et conventions](documentation/UNITS.md)
- [Comparaison avec Photivra](documentation/PHOTIVRA_COMPARISON.md)

## Socle technique visé

- C++17
- CMake
- API C++ et façade C ABI
- Linux, Windows et Android
- Tests automatisés des formules et des cas limites

La cible CMake `Phanelie::PhotoCore` peut être construite en bibliothèque partagée (par défaut) ou statique avec `PHANELIE_BUILD_SHARED`. CMake génère `phanelie/export.h` pour gérer l’export/import des symboles et l’installe avec les en-têtes publics. Après installation, les projets CMake peuvent la charger avec `find_package(PhaneliePhotoCore CONFIG REQUIRED)`. Un exemple est disponible dans [examples/installed-consumer](examples/installed-consumer/). L’API C ABI destinée à Dart FFI n’est pas encore présente.

## Principe de compatibilité

Les résultats du noyau devront préserver les conventions et comportements validés de l’application Phanélie, notamment ses pas d’exposition en tiers d’IL, ses valeurs physiques exactes distinctes des libellés arrondis, et ses conventions de capteurs.

## Licence

À définir avant toute diffusion de versions distribuées.
