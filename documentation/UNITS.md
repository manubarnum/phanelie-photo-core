# Unités et conventions

Toute fonction du noyau doit respecter ces conventions ou documenter explicitement une exception.

| Grandeur | Unité interne / API |
|---|---|
| Longueurs, distances, focales | millimètre (mm) |
| Durées d’exposition | seconde (s) |
| Ouverture | nombre f (sans unité) |
| Sensibilité | ISO (valeur numérique) |
| Angles | degré (°) |
| Écart d’exposition | IL / EV ; tiers entiers dans les API à index Phanélie |
| Grandissement | rapport sans unité |

## Règles

- Ne jamais mélanger mètres et millimètres implicitement.
- Convertir les valeurs saisies en mètres par une interface avant l'appel au noyau.
- Utiliser les valeurs physiques exactes dans les calculs.
- Garder les valeurs arrondies destinées à l'affichage hors des calculs.
- Préciser les unités dans les noms de paramètres lorsque nécessaire, par exemple focal_length_mm ou exposure_time_seconds.
- Les durées de `PhysicalExposure` sont en secondes, l’ouverture est un nombre f sans unité et ISO une valeur numérique. Les champs `*_index` sont des indices de table, pas des valeurs physiques.
- `delta_thirds` et `nd_density_thirds` comptent des tiers d’IL entiers, sans conversion flottante implicite.
