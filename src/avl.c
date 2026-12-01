/*
 * avl.c — Arbre binaire de recherche équilibré (AVL).
 *
 * Après chaque insertion, on remonte le chemin et on rééquilibre les nœuds
 * dont le facteur d'équilibre (hauteur gauche - hauteur droite) vaut ±2,
 * à l'aide de rotations simples ou doubles. La hauteur reste en O(log n),
 * donc recherche et insertion se font en O(log n) même si le fichier est trié
 * (un arbre binaire non équilibré dégénérerait alors en liste).
 */
#include "avl.h"
#include "ui.h"

#include <stdlib.h>

uint64_t avl_make_key(uint16_t year, uint32_t collision_id)
{
    return (uint64_t)year * KEY_FACTOR + collision_id;
}

static int height(const CrashNode *node)
{
    return (node == NULL) ? 0 : node->height;
}

static void update_height(CrashNode *node)
{
    int left = height(node->left);
    int right = height(node->right);
    node->height = (int8_t)(1 + (left > right ? left : right));
}

/*        y              x
 *       / \            / \
 *      x   C   ==>    A   y
 *     / \                / \
 *    A   B              B   C        */
static CrashNode *rotate_right(CrashNode *y)
{
    CrashNode *x = y->left;
    y->left = x->right;
    x->right = y;
    update_height(y);
    update_height(x);
    return x;
}

/* Rotation symétrique de la précédente. */
static CrashNode *rotate_left(CrashNode *x)
{
    CrashNode *y = x->right;
    x->right = y->left;
    y->left = x;
    update_height(x);
    update_height(y);
    return y;
}

/* Rééquilibre node si nécessaire et renvoie la nouvelle racine du sous-arbre. */
static CrashNode *rebalance(CrashNode *node)
{
    update_height(node);
    int balance = height(node->left) - height(node->right);

    if (balance > 1) {                                   /* trop lourd à gauche */
        if (height(node->left->left) < height(node->left->right)) {
            node->left = rotate_left(node->left);        /* cas gauche-droite */
        }
        return rotate_right(node);
    }
    if (balance < -1) {                                  /* trop lourd à droite */
        if (height(node->right->right) < height(node->right->left)) {
            node->right = rotate_right(node->right);     /* cas droite-gauche */
        }
        return rotate_left(node);
    }
    return node;
}

/*
 * Insère la clé si elle n'existe pas encore.
 * *node reçoit le nœud (nouveau ou déjà existant) qui porte cette clé.
 * Renvoie la nouvelle racine de l'arbre.
 */
CrashNode *avl_insert(CrashNode *root, uint64_t key, CrashNode **node)
{
    if (root == NULL) {
        CrashNode *created = xcalloc(1, sizeof *created);
        created->key = key;
        created->height = 1;
        *node = created;
        return created;
    }
    if (key < root->key) {
        root->left = avl_insert(root->left, key, node);
    } else if (key > root->key) {
        root->right = avl_insert(root->right, key, node);
    } else {
        *node = root;           /* accident déjà présent : rien à rééquilibrer */
        return root;
    }
    return rebalance(root);
}

/* Recherche itérative : renvoie le nœud ou NULL. */
CrashNode *avl_search(CrashNode *root, uint64_t key)
{
    while (root != NULL && root->key != key) {
        root = (key < root->key) ? root->left : root->right;
    }
    return root;
}

int avl_height(const CrashNode *root)
{
    return height(root);
}

/* Libération en parcours postfixe (enfants avant le parent). */
void avl_free(CrashNode *root)
{
    if (root == NULL) {
        return;
    }
    avl_free(root->left);
    avl_free(root->right);
    vehicle_list_free(root->vehicles);
    free(root);
}
