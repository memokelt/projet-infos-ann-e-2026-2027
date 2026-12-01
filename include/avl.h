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

typedef struct CrashNode {
    struct CrashNode *left;
    struct CrashNode *right;
    Vehicle          *vehicles;   /* liste des véhicules de l'accident */
    uint64_t          key;
    int8_t            height;     /* hauteur du sous-arbre (feuille = 1) */
} CrashNode;

uint64_t   avl_make_key(uint16_t year, uint32_t collision_id);
CrashNode *avl_insert(CrashNode *root, uint64_t key, CrashNode **node);
CrashNode *avl_search(CrashNode *root, uint64_t key);
int        avl_height(const CrashNode *root);
void       avl_free(CrashNode *root);

#endif
