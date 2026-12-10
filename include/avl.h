/*
 * avl.h — Arbre AVL d'accidents.
 *
 * Chaque nœud représente un accident, identifié par une clé numérique
 * qui combine l'année et le collision_id :
 *     clé = année * 100 000 000 + collision_id   (ex : 200500000001)
 */
#ifndef AVL_H
#define AVL_H

#include <stdint.h>
#include "crash_list.h"

#define KEY_FACTOR 100000000ULL   /* collision_id tient sur 8 chiffres */

typedef struct Arbre {
    uint64_t       cle;        // année * 100000000 + collision_id
    Vehicle      *vehicules;  // liste des véhicules de l'accident
    struct Arbre  *fg;         // fils gauche
    struct Arbre  *fd;         // fils droit
    int            equilibre;  // hauteur(fd) - hauteur(fg)
} Arbre;

uint64_t avl_make_key(uint16_t year, uint32_t collision_id);   // on la garde
Arbre   *creerArbre(uint64_t cle);
Arbre   *insertionAVL(Arbre *a, uint64_t cle, int *h, Arbre **trouve);
Arbre   *recherche(Arbre *a, uint64_t cle);
int      hauteur(Arbre *a);
void     libererArbre(Arbre *a);

#endif
