---
title: "Projet Crash Tech — Rapport"
subtitle: "préING2 — 2026-2027"
author: "Sami Mosbah — Lohan Limea (groupe de TD [à compléter])"
---

> **Brouillon : la répartition du travail et le planning sont une proposition à adapter à ce que chacun a réellement fait. Il reste à compléter le groupe de TD.**

# 1. Présentation

Crash Tech est un programme C qui lit le fichier des accidents de la route de l'ONISR (2005-2024 : 2 887 353 lignes, 1 286 097 accidents) et propose quatre modes : `YEAR_DATA`, `AGE_DATA`, `CRASH_DATA` et le mode bonus `PLACE_DU_MORT`. Le fichier `README.md` explique comment compiler, lancer et utiliser le programme.

# 2. Choix techniques

| Mode | Structure | Justification |
|------|-----------|---------------|
| YEAR_DATA | tableau statique `YearStats[20]` | Le nombre d'années est connu (20) : accès direct par `année - 2005`. |
| AGE_DATA | liste chaînée triée, un chaînon par âge | Le nombre d'âges n'est pas connu à l'avance. Chaque chaînon contient un tableau 4×3 de compteurs (type × genre), ce qui permet d'appliquer n'importe quel filtre sans relire le fichier. |
| CRASH_DATA | AVL de clé année × 10^8^ + collision_id, et dans chaque nœud une liste de véhicules, chacun avec sa liste de victimes | Recherche en O(log n). L'équilibrage garde l'arbre à une hauteur de 21 à 24 pour 1,29 million d'accidents (21 avec le fichier trié, 24 avec le fichier mélangé). Sans équilibrage, un fichier trié transformerait l'arbre en liste. |

**Lecture du fichier.** Le fichier est lu ligne par ligne avec `fgets`, sans jamais être chargé en entier en mémoire. Chaque champ est converti avec `strtol` et sa valeur est contrôlée. À la première anomalie, le programme s'arrête en indiquant le numéro de ligne et le nom de la colonne.

**Comptage des accidents distincts (YEAR_DATA).** Une ligne correspond à une victime, donc un même accident apparaît sur plusieurs lignes. Pour ne le compter qu'une fois, on garde pendant le chargement un tableau de bits par année : le bit numéro `collision_id` passe à 1 la première fois qu'on rencontre l'accident. Cette méthode fonctionne que le fichier soit trié ou mélangé, et ces tableaux sont libérés dès la fin du chargement.

**Économie de mémoire.** Chaque donnée utilise le plus petit type entier qui la contient (`int8_t`, `uint16_t`, `uint32_t`). Une victime occupe 16 octets, un véhicule 24 et un nœud de l'AVL 40. Mesures sur le gros fichier : environ 13 Mo pour `YEAR_DATA` et `AGE_DATA`, environ 215 Mo pour `CRASH_DATA`. Valgrind signale 0 fuite et 0 erreur dans les quatre modes.

**Performances sur le gros fichier.** Environ 0,4 s pour `YEAR_DATA`, 0,6 s pour `AGE_DATA` et 4 s pour charger `CRASH_DATA`.

# 3. Répartition du travail

| Membre | Tâches |
|--------|--------|
| Sami Mosbah | Lecture et vérification du CSV (`csv.c`), module d'affichage (`ui.c`), mode `YEAR_DATA` et son bonus, mode `AGE_DATA` (liste chaînée, pyramide, filtres, tranches d'âge), Makefile |
| Lohan Limea | Arbre AVL (`avl.c`), listes de véhicules et de victimes (`crash_list.c`), mode `CRASH_DATA`, mode bonus `PLACE_DU_MORT`, programme principal (`main.c`) |
| Les deux | Tests (petits et gros fichiers, Valgrind, fichiers invalides), README, rapport, préparation de la soutenance |

# 4. Planning de réalisation

| Semaine | Travail réalisé |
|---------|-----------------|
| Semaine 1 | Lecture du sujet et des données, choix des structures, découpage en modules, Makefile. Sami : lecture du CSV. Lohan : AVL. |
| Semaine 2 | Sami : `YEAR_DATA` puis `AGE_DATA`. Lohan : listes de véhicules et de victimes, `CRASH_DATA`. |
| Semaine 3 | Bonus (tranches d'âge, meilleures/pires années, `PLACE_DU_MORT`), tests sur le gros fichier, Valgrind, README et rapport. Rendu le 12/12/2026. |

# 5. Limitations

- Le mode `YEAR_DATA` ne traite que les années 2005 à 2024, comme le demande le sujet. Les lignes d'autres années sont ignorées et le programme indique combien il en a écarté.
- L'âge est calculé à partir des années seulement (année de l'accident − année de naissance), ce qui peut donner un an d'écart avec l'âge réel. Les âges inconnus (année de naissance `0000`), négatifs ou supérieurs à 120 ans sont écartés et comptés à part.
- Dans le fichier, le type de trajet est renseigné sur la ligne du conducteur. Pour chaque véhicule, on retient donc la première valeur renseignée.
- L'identifiant d'accident doit tenir sur 8 chiffres pour que la clé de l'AVL reste unique.
- La recherche par clé complète utilise le type `long`. Elle suppose donc une machine 64 bits Linux, comme celles de l'école.
- Les données sont rechargées à chaque lancement : il n'y a pas de sauvegarde entre deux exécutions.

# 6. Bonus réalisés

- **AGE_DATA** : affichage par tranches d'âge de largeur choisie (5 ans, 10 ans…).
- **YEAR_DATA** : meilleure et pire année pour sept critères (accidents, personnes impliquées, tués, blessés graves, blessés légers, total des blessés, taux de mortalité), ainsi qu'un tableau récapitulatif de toutes les années.
- **PLACE_DU_MORT** : sur le gros fichier, **10,30 %** des personnes tuées étaient à la place du passager avant. Le mode affiche aussi la répartition des tués et le taux de mortalité pour chaque place.
- **CRASH_DATA** : recherche possible par clé complète sur 12 chiffres.
- Interface en couleurs (désactivée automatiquement hors terminal), saisies sécurisées, barre de progression pendant le chargement.
