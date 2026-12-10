/*
 * avl.c — Arbre AVL d'accidents (algorithmes du cours Informatique 3, chapitre V).
 *
 * Chaque nœud contient un champ equilibre = hauteur(fd) - hauteur(fg).
 * Après une insertion, on met à jour les équilibres en remontant
 * (paramètre h), et on rééquilibre par rotations quand |equilibre| = 2.
 */
#include "avl.h"
#include "ui.h"

#include <stdlib.h>

uint64_t avl_make_key(uint16_t year, uint32_t collision_id)
{
    return (uint64_t)year * KEY_FACTOR + collision_id;
}

/* ---------------------- Création d'un nœud ---------------------- */

Arbre *creerArbre(uint64_t cle)
{
    Arbre *noeud = xcalloc(1, sizeof(Arbre));  // malloc + vérification NULL
    noeud->cle = cle;
    noeud->vehicules = NULL;   // pas encore de véhicule
    noeud->fg = NULL;          // pas de fils à la création
    noeud->fd = NULL;
    noeud->equilibre = 0;      // une feuille est équilibrée
    return noeud;
}

/* ---------------------- Petites fonctions utiles ---------------------- */

static int max(int a, int b)
{
    if (a > b) {
        return a;
    }
    return b;
}

static int min(int a, int b)
{
    if (a < b) {
        return a;
    }
    return b;
}

static int max3(int a, int b, int c)
{
    return max(max(a, b), c);
}

static int min3(int a, int b, int c)
{
    return min(min(a, b), c);
}

/* ---------------------- Rotations ---------------------- */

/* Rotation simple à gauche : le fils droit (pivot) devient la racine. */
static Arbre *rotationGauche(Arbre *a)
{
    Arbre *pivot = a->fd;
    int eq_a = a->equilibre;
    int eq_p = pivot->equilibre;

    a->fd = pivot->fg;
    pivot->fg = a;

    a->equilibre = eq_a - max(eq_p, 0) - 1;
    pivot->equilibre = min3(eq_a - 2, eq_a + eq_p - 2, eq_p - 1);
    return pivot;   // le pivot est la nouvelle racine du sous-arbre
}

/* Rotation simple à droite : le fils gauche (pivot) devient la racine. */
static Arbre *rotationDroite(Arbre *a)
{
    Arbre *pivot = a->fg;
    int eq_a = a->equilibre;
    int eq_p = pivot->equilibre;

    a->fg = pivot->fd;
    pivot->fd = a;

    a->equilibre = eq_a - min(eq_p, 0) + 1;
    pivot->equilibre = max3(eq_a + 2, eq_a + eq_p + 2, eq_p + 1);
    return pivot;
}

/* Double rotation gauche : rotation droite du fils droit, puis rotation gauche. */
static Arbre *doubleRotationGauche(Arbre *a)
{
    a->fd = rotationDroite(a->fd);
    return rotationGauche(a);
}

/* Double rotation droite : rotation gauche du fils gauche, puis rotation droite. */
static Arbre *doubleRotationDroite(Arbre *a)
{
    a->fg = rotationGauche(a->fg);
    return rotationDroite(a);
}

/* Choisit la bonne rotation selon l'équilibre du nœud. */
static Arbre *equilibrerAVL(Arbre *a)
{
    if (a->equilibre >= 2) {                 // sous-arbre droit trop profond
        if (a->fd->equilibre >= 0) {
            return rotationGauche(a);
        }
        return doubleRotationGauche(a);
    }
    if (a->equilibre <= -2) {                // sous-arbre gauche trop profond
        if (a->fg->equilibre <= 0) {
            return rotationDroite(a);
        }
        return doubleRotationDroite(a);
    }
    return a;                                // déjà équilibré
}

/* ---------------------- Insertion ---------------------- */

/*
 * Insère la clé dans l'AVL (si elle n'y est pas déjà).
 *   h      : variation de hauteur, utilisée en remontant (comme dans le cours)
 *   trouve : reçoit le nœud qui porte cette clé (nouveau ou déjà existant)
 * Renvoie la nouvelle racine du sous-arbre.
 */
Arbre *insertionAVL(Arbre *a, uint64_t cle, int *h, Arbre **trouve)
{
    if (a == NULL) {                         // place libre : on crée le nœud
        *h = 1;
        a = creerArbre(cle);
        *trouve = a;
        return a;
    } else if (cle < a->cle) {               // à gauche
        a->fg = insertionAVL(a->fg, cle, h, trouve);
        *h = -*h;
    } else if (cle > a->cle) {               // à droite
        a->fd = insertionAVL(a->fd, cle, h, trouve);
    } else {                                 // clé déjà présente
        *h = 0;
        *trouve = a;
        return a;
    }

    if (*h != 0) {                           // la hauteur a changé en dessous
        a->equilibre = a->equilibre + *h;
        a = equilibrerAVL(a);
        if (a->equilibre == 0) {
            *h = 0;                          // les ancêtres ne changent plus
        } else {
            *h = 1;
        }
    }
    return a;
}

/* ---------------------- Recherche ---------------------- */

Arbre *recherche(Arbre *a, uint64_t cle)
{
    if (a == NULL) {
        return NULL;                         // pas trouvé
    } else if (cle == a->cle) {
        return a;                            // trouvé
    } else if (cle < a->cle) {
        return recherche(a->fg, cle);        // on cherche à gauche
    } else {
        return recherche(a->fd, cle);        // on cherche à droite
    }
}

/* ---------------------- Hauteur et libération ---------------------- */

int hauteur(Arbre *a)
{
    if (a == NULL) {
        return 0;
    }
    return 1 + max(hauteur(a->fg), hauteur(a->fd));
}

/* Libère l'arbre : d'abord les fils, puis le nœud (parcours postfixe). */
void libererArbre(Arbre *a)
{
    if (a == NULL) {
        return;
    }
    libererArbre(a->fg);
    libererArbre(a->fd);
    vehicle_list_free(a->vehicules);
    free(a);
}