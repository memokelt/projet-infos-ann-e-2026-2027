/*
 * ui.h — Fonctions utilitaires communes à tous les modes :
 *   - gestion des erreurs fatales et des allocations sécurisées ;
 *   - saisie robuste d'entiers au clavier ;
 *   - affichage (couleurs ANSI, titres, barres, nombres formatés) ;
 *   - libellés lisibles des codes du fichier CSV.
 */
#ifndef UI_H
#define UI_H

#include <stddef.h>

/* ---- Couleurs ANSI (désactivées si la sortie n'est pas un terminal) ---- */
extern int couleurs_actives;                       /* 1 si les couleurs sont actives */
#define COULEUR(code) (couleurs_actives ? (code) : "")
#define NORMAL   "\033[0m"
#define GRAS    "\033[1m"
#define PALE     "\033[2m"
#define ROUGE     "\033[31m"
#define VERT   "\033[32m"
#define JAUNE  "\033[33m"
#define BLEU    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"

/* Taille minimale du tampon à fournir à formaterNombre() */
#define TAILLE_NOMBRE 32

/* ---- Initialisation / erreurs / mémoire ---- */
void  initAffichage(void);
void  erreurFatale(const char *format, ...);
void *allouer(size_t compteur, size_t taille);

/* ---- Saisie ---- */
int lireEntier(const char *question, long min, long max, long *resultat);

/* ---- Affichage ---- */
void        afficherTitre(const char *titre);
void        afficherSeparateur(int largeur);
void        alignerGauche(const char *texte, int largeur);
void        alignerDroite(const char *texte, int largeur);
void        repeter(const char *motif, int compteur);
const char *formaterNombre(unsigned long valeur, char *tampon);
double      pourcentage(unsigned long partie, unsigned long total);

/* ---- Libellés des codes du fichier ---- */
const char *libelleGravite(int code);
const char *libelleTypeUsager(int code);
const char *libelleGenre(int code);
const char *libelleTrajet(int code);
const char *libellePlace(int code);

#endif
