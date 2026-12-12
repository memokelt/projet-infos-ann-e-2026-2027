/*
 * ui.c — Implémentation des fonctions utilitaires (voir ui.h).
 */
#include "ui.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int couleurs_actives = 0;

/* Active les couleurs seulement si stdout est un terminal
 * et si la variable d'environnement NO_COLOR n'est pas définie. */
void initAffichage(void)
{
    couleurs_actives = isatty(STDOUT_FILENO) && getenv("NO_COLOR") == NULL;
}

/* Affiche un message d'erreur explicite sur stderr puis arrête le programme.
 * (Le sujet n'impose pas de libérer la mémoire en cas d'erreur.) */
void erreurFatale(const char *format, ...)
{
    va_list arguments;
    fflush(stdout);
    fprintf(stderr, "%sErreur : %s", COULEUR(ROUGE), COULEUR(NORMAL));
    va_start(arguments, format);
    vfprintf(stderr, format, arguments);
    va_end(arguments);
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

/* calloc qui ne renvoie jamais NULL : arrêt propre si la mémoire manque. */
void *allouer(size_t compteur, size_t taille)
{
    void *zone = calloc(compteur, taille);
    if (zone == NULL) {
        erreurFatale("mémoire insuffisante (allocation de %zu octets impossible)",
                    compteur * taille);
    }
    return zone;
}

/*
 * Lit un entier compris entre min et max au clavier.
 * Redemande tant que la saisie est invalide.
 * Renvoie 1 si une valeur a été lue, 0 si l'entrée standard est fermée (EOF).
 */
int lireEntier(const char *question, long min, long max, long *resultat)
{
    char tampon[64];

    for (;;) {
        printf("%s%s%s", COULEUR(GRAS), question, COULEUR(NORMAL));
        fflush(stdout);

        if (fgets(tampon, sizeof tampon, stdin) == NULL) {
            printf("\n");
            return 0;                                   /* EOF : on quitte */
        }
        /* Ligne trop longue : on vide le reste pour ne pas la relire ensuite */
        if (strchr(tampon, '\n') == NULL && !feof(stdin)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {
            }
            printf("%s  Saisie trop longue.%s\n", COULEUR(ROUGE), COULEUR(NORMAL));
            continue;
        }

        char *fin;
        errno = 0;
        long valeur = strtol(tampon, &fin, 10);
        int aucun_chiffre = (fin == tampon);
        while (isspace((unsigned char)*fin)) {
            fin++;
        }

        if (aucun_chiffre || *fin != '\0' || errno == ERANGE) {
            printf("%s  Saisie invalide : entrez un nombre entier.%s\n", COULEUR(ROUGE), COULEUR(NORMAL));
        } else if (valeur < min || valeur > max) {
            printf("%s  Valeur hors limites (entre %ld et %ld).%s\n",
                   COULEUR(ROUGE), min, max, COULEUR(NORMAL));
        } else {
            *resultat = valeur;
            return 1;
        }
    }
}

/* Nombre de caractères affichés d'une chaîne UTF-8
 * (on ne compte pas les octets de continuation 10xxxxxx). */
static int largeurTexte(const char *texte)
{
    int largeur = 0;
    for (; *texte != '\0'; texte++) {
        if (((unsigned char)*texte & 0xC0) != 0x80) {
            largeur++;
        }
    }
    return largeur;
}

/* Affiche text aligné à gauche sur width colonnes (gère les accents). */
void alignerGauche(const char *texte, int largeur)
{
    printf("%s", texte);
    for (int i = largeurTexte(texte); i < largeur; i++) {
        putchar(' ');
    }
}

/* Affiche text aligné à droite sur width colonnes. */
void alignerDroite(const char *texte, int largeur)
{
    for (int i = largeurTexte(texte); i < largeur; i++) {
        putchar(' ');
    }
    printf("%s", texte);
}

/* Affiche count fois le motif glyph (qui peut être un caractère UTF-8). */
void repeter(const char *motif, int compteur)
{
    for (int i = 0; i < compteur; i++) {
        fputs(motif, stdout);
    }
}

void afficherSeparateur(int largeur)
{
    printf("%s", COULEUR(PALE));
    repeter("─", largeur);
    printf("%s\n", COULEUR(NORMAL));
}

/* Affiche un titre encadré. */
void afficherTitre(const char *titre)
{
    const int largeur = 62;
    printf("\n%s╔", COULEUR(CYAN));
    repeter("═", largeur);
    printf("╗\n║  %s", COULEUR(GRAS));
    alignerGauche(titre, largeur - 2);
    printf("%s%s║\n╚", COULEUR(NORMAL), COULEUR(CYAN));
    repeter("═", largeur);
    printf("╝%s\n", COULEUR(NORMAL));
}

/* Écrit value avec des espaces entre les milliers (ex : 1 286 097). */
const char *formaterNombre(unsigned long valeur, char *tampon)
{
    char chiffres[TAILLE_NOMBRE];
    int longueur = snprintf(chiffres, sizeof chiffres, "%lu", valeur);
    int position = 0;

    for (int i = 0; i < longueur; i++) {
        if (i > 0 && (longueur - i) % 3 == 0) {
            tampon[position++] = ' ';
        }
        tampon[position++] = chiffres[i];
    }
    tampon[position] = '\0';
    return tampon;
}

/* Pourcentage sans risque de division par zéro. */
double pourcentage(unsigned long partie, unsigned long total)
{
    return total == 0 ? 0.0 : 100.0 * (double)partie / (double)total;
}

/* ------------------------- Libellés ------------------------- */

const char *libelleGravite(int code)
{
    switch (code) {
    case 1: return "Indemne";
    case 2: return "Tué";
    case 3: return "Blessé grave";
    case 4: return "Blessé léger";
    default: return "Non renseigné";
    }
}

const char *libelleTypeUsager(int code)
{
    switch (code) {
    case 1: return "Conducteur";
    case 2: return "Passager";
    case 3: return "Piéton";
    default: return "Non renseigné";
    }
}

const char *libelleGenre(int code)
{
    switch (code) {
    case 1: return "Masculin";
    case 2: return "Féminin";
    default: return "Non renseigné";
    }
}

const char *libelleTrajet(int code)
{
    if (code <= 0) {
        return "Non renseigné";
    }
    switch (code) {
    case 1: return "Domicile - travail";
    case 2: return "Domicile - école";
    case 3: return "Courses - achats";
    case 4: return "Déplacement professionnel";
    case 5: return "Loisirs";
    default: return "Autre";
    }
}

/* Places selon la nomenclature de l'ONISR. */
const char *libellePlace(int code)
{
    switch (code) {
    case 1:  return "Conducteur";
    case 2:  return "Passager avant";
    case 3:  return "Arrière droit";
    case 4:  return "Arrière gauche";
    case 5:  return "Arrière milieu";
    case 6:  return "Avant milieu";
    case 7:  return "Milieu droit";
    case 8:  return "Milieu milieu";
    case 9:  return "Milieu gauche";
    case 10: return "Piéton";
    default: return "Non renseignée";
    }
}
