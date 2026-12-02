# Crash Tech

Programme C qui calcule des statistiques sur les accidents de la route survenus en France entre 2005 et 2024 (données de l'ONISR).

Projet préING2, CY Tech, 2026-2027, réalisé en binôme par **Sami Mosbah** et **Lohan Limea**.

## Compilation

Il faut `gcc` et `make` (sous Linux ou WSL).

```bash
make          # compile et produit l'exécutable ./crashTech
make clean    # supprime les fichiers .o et l'exécutable
```

## Exécution

```bash
./crashTech <MODE> <fichier.csv>
```

Deux arguments sont obligatoires : le **mode** et le **fichier de données**. Le fichier doit être un CSV séparé par des `;`, avec 9 colonnes :

```
year;collision_id;vehicle_id;location;user_type;severity;gender;birth_year;purpose
```

La ligne d'en-tête est facultative. Le fichier peut être trié ou mélangé, avec des fins de ligne Unix ou Windows.

| Mode | Structure | Ce que fait le mode |
|------|-----------|---------------------|
| `YEAR_DATA` | tableau statique (20 cases) | Statistiques d'une année : nombre d'accidents et nombre de victimes par gravité |
| `AGE_DATA` | liste chaînée (1 chaînon par âge) | Pyramide des âges par genre ou par type d'usager, avec filtres |
| `CRASH_DATA` | AVL → liste de véhicules → liste de victimes | Fiche complète d'un accident, retrouvé par son année et son identifiant |
| `PLACE_DU_MORT` | tableau (bonus) | Pourcentage des tués qui étaient à la place du passager avant |

Exemples avec les petits fichiers fournis dans `data/` :

```bash
./crashTech YEAR_DATA     data/small_sorted.csv
./crashTech AGE_DATA      data/small2_shuffled.csv
./crashTech CRASH_DATA    data/small2_sorted.csv
./crashTech PLACE_DU_MORT data/small_shuffled.csv
```

Le gros fichier (`cy_crash_tech_big_*.csv`, 90 Mo) n'est pas dans le dépôt. Il s'utilise de la même façon :
`./crashTech CRASH_DATA chemin/vers/cy_crash_tech_big_sorted.csv`.

## Utilisation des menus

Chaque mode affiche un menu numéroté. On tape le numéro voulu puis Entrée, et `0` permet de quitter. Une saisie invalide (lettres, nombre hors limites) est refusée et le programme repose la question.

### YEAR_DATA
1. **Consulter une année** : nombre d'accidents, nombre de personnes impliquées, et pour chaque gravité (tués, blessés graves, blessés légers, indemnes) le nombre, le pourcentage et une barre.
2. **Tableau récapitulatif** : les 20 années côte à côte, avec une ligne de totaux.
3. **Meilleures et pires années** (bonus) : pour chaque critère (accidents, tués, blessés, taux de mortalité…).

### AGE_DATA
1. **Pyramide des âges par genre** : hommes à gauche, femmes à droite, les plus âgés en haut.
2. **Répartition par type d'usager** : conducteurs, passagers et piétons, avec une barre empilée.
3. **Filtres** : afficher un seul type d'usager et/ou un seul genre. Par exemple, type = 3 et genre = 2 donne la répartition par âge des femmes piétonnes.
4. **Tranches d'âge** (bonus) : regrouper les âges par 5 ans, 10 ans, etc.

Les pourcentages sont calculés sur l'ensemble de la sélection. Les victimes dont l'âge, le type ou le genre n'est pas renseigné sont exclues, et le programme indique combien il en a écarté.

### CRASH_DATA
1. Recherche par **année** puis **identifiant** (`1` et `00000001` sont acceptés tous les deux).
2. Recherche par **clé complète** sur 12 chiffres, par exemple `200500000001`.

La fiche affiche le bilan de l'accident, puis chaque véhicule avec son type de trajet et la liste de ses victimes (type, place, âge, genre, gravité). Si aucun accident ne correspond, le programme l'indique.

## Gestion des erreurs

Le programme s'arrête avec un message explicite (code de retour 1) dans ces cas :
- nombre d'arguments incorrect ou mode inconnu ;
- fichier introuvable, vide ou sans aucune donnée ;
- ligne invalide : mauvais nombre de colonnes, valeur non numérique ou hors limites, ligne trop longue. Le message donne le **numéro de la ligne** et le **nom de la colonne** en cause.

Les couleurs ne s'affichent que dans un terminal. On peut les désactiver avec `NO_COLOR=1 ./crashTech …`.

## Organisation du code

```
include/            fichiers d'en-tête (.h)
src/main.c          lecture des arguments, choix du mode
src/csv.c           lecture et vérification du fichier, ligne par ligne
src/ui.c            saisie, affichage, libellés, erreurs, allocations
src/year_data.c     mode YEAR_DATA
src/age_data.c      mode AGE_DATA
src/avl.c           arbre AVL (insertion, rotations, recherche, libération)
src/crash_list.c    listes chaînées de véhicules et de victimes
src/crash_data.c    mode CRASH_DATA
src/place_data.c    mode bonus PLACE_DU_MORT
data/               petits fichiers de test
```
