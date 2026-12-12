/*
 * avl.h — Arbre AVL d'accidents.
 *
 * Chaque nœud représente un accident, identifié par une clé numérique
 * qui combine l'année et le id_accident :
 *     clé = année * 100 000 000 + id_accident   (ex : 200500000001)
 */
#ifndef AVL_H
#define AVL_H

#include <stdint.h>
#include "crash_list.h"

#define FACTEUR_CLE 100000000ULL   /* id_accident tient sur 8 chiffres */

typedef struct Arbre {
    uint64_t       cle;        // année * 100000000 + id_accident
    Vehicule      *vehicules;  // liste des véhicules de l'accident
    struct Arbre  *fg;         // fils gauche
    struct Arbre  *fd;         // fils droit
    int            equilibre;  // hauteur(fd) - hauteur(fg)
} Arbre;

uint64_t creerCle(uint16_t annee, uint32_t id_accident);   // on la garde
Arbre   *creerArbre(uint64_t cle);
Arbre   *insertionAVL(Arbre *a, uint64_t cle, int *h, Arbre **trouve);
Arbre   *recherche(Arbre *a, uint64_t cle);
int      hauteur(Arbre *a);
void     libererArbre(Arbre *a);

#endif
