/*
 * age_data.c — Mode AGE_DATA.
 *
 * Le nombre d'âges différents n'est pas connu à l'avance : on construit une
 * liste chaînée triée par âge croissant, avec un chaînon par âge rencontré.
 * Chaque chaînon contient un petit tableau 4 x 3 de compteurs
 * (type d'usager x genre), ce qui permet d'appliquer n'importe quel filtre
 * à l'affichage sans relire le fichier.
 *
 * Âge = année de l'accident - année de naissance.
 * Les victimes dont l'âge est inconnu ou incohérent sont comptées à part.
 */
#include "age_data.h"
#include "csv.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>

/* Filtres choisis par l'utilisateur (0 = tous). */
typedef struct {
    int type;     /* 0, 1 conducteur, 2 passager, 3 piéton */
    int genre;   /* 0, 1 masculin, 2 féminin */
} Filtres;

/* ----------------------------- Liste chaînée ----------------------------- */

/* Crée un chaînon pour l'âge donné (compteurs à 0, pas de suivant). */
static Chainon *creationChainon(uint8_t age)
{
    Chainon *c = allouer(1, sizeof(Chainon));   // malloc + vérification NULL, compteurs à 0
    c->age = age;
    c->suivant = NULL;
    return c;
}

/*
 * Cherche le chaînon de l'âge demandé et le crée s'il n'existe pas,
 * en gardant la liste triée par âge croissant.
 * *trouve reçoit le chaînon de cet âge.
 * Renvoie la tête de liste (elle change si on insère au début).
 */
static Chainon *ajouterAge(Chainon *pliste, uint8_t age, Chainon **trouve)
{
    Chainon *nouveau;
    Chainon *p1;

    /* Cas 1 : liste vide ou âge plus petit que le premier -> insertion en tête */
    if (pliste == NULL || age < pliste->age) {
        nouveau = creationChainon(age);
        nouveau->suivant = pliste;
        *trouve = nouveau;
        return nouveau;
    }

    /* Cas 2 : on avance tant que l'âge suivant est plus petit */
    p1 = pliste;
    while (p1->suivant != NULL && p1->suivant->age < age) {
        p1 = p1->suivant;
    }

    /* Cas 3 : l'âge existe déjà */
    if (p1->age == age) {
        *trouve = p1;
        return pliste;
    }
    if (p1->suivant != NULL && p1->suivant->age == age) {
        *trouve = p1->suivant;
        return pliste;
    }

    /* Cas 4 : insertion après p1 (d'abord relier le nouveau, puis p1) */
    nouveau = creationChainon(age);
    nouveau->suivant = p1->suivant;
    p1->suivant = nouveau;
    *trouve = nouveau;
    return pliste;
}

/* Libère toute la liste, chaînon par chaînon. */
static void libererListe(Chainon *pliste)
{
    Chainon *p1;
    while (pliste != NULL) {
        p1 = pliste;
        pliste = pliste->suivant;
        free(p1);
    }
}

/* Lit le fichier et construit la liste. *unknown reçoit le nombre de
 * victimes dont l'âge n'a pas pu être calculé. */
static Chainon *charger(const char *chemin, unsigned long *inconnus)
{
    LecteurCsv lecteur;
    Enregistrement enr;
    Chainon *tete = NULL;

    *inconnus = 0;
    ouvrirCsv(&lecteur, chemin);
    while (lireEnregistrement(&lecteur, &enr)) {
        int age = (int)enr.annee - (int)enr.annee_naissance;
        if (enr.annee_naissance == 0 || age < 0 || age > AGE_MAX) {
            (*inconnus)++;
            continue;
        }
        int type = (enr.type_usager >= 1 && enr.type_usager <= 3) ? enr.type_usager : 0;
        int genre = (enr.genre == 1 || enr.genre == 2) ? enr.genre : 0;

        Chainon *chainon;
        tete = ajouterAge(tete, (uint8_t)age, &chainon);
        chainon->compteur[type][genre]++;
    }
    fermerCsv(&lecteur);
    return tete;
}

/* ------------------------------ Calculs ------------------------------ */

/* Somme des compteurs qui respectent les filtres type/genre
 * (0 = toutes les valeurs connues, les « non renseignés » sont exclus). */
static unsigned long somme(const uint32_t compteur[NB_TYPES][NB_GENRES], int type, int genre)
{
    unsigned long total = 0;
    for (int t = 1; t < NB_TYPES; t++) {
        for (int g = 1; g < NB_GENRES; g++) {
            if ((type == 0 || t == type) && (genre == 0 || g == genre)) {
                total += compteur[t][g];
            }
        }
    }
    return total;
}

static void afficherFiltres(const Filtres *f)
{
    printf("  Filtres : type = %s%s%s, genre = %s%s%s\n",
           COULEUR(GRAS), f->type ? libelleTypeUsager(f->type) : "Tous", COULEUR(NORMAL),
           COULEUR(GRAS), f->genre ? libelleGenre(f->genre) : "Tous", COULEUR(NORMAL));
}

/* ------------------------- Vue 1 : pyramide par genre ------------------------- */

#define DEMI_LARGEUR 28   /* largeur maximale d'une demi-barre */

static void afficherPyramideGenres(const Chainon *tete, const Filtres *f)
{
    /* La liste est triée du plus jeune au plus âgé, mais une pyramide
     * s'affiche avec les plus âgés en haut : on range donc les chaînons
     * dans un tableau pour pouvoir les parcourir à l'envers.
     * Il y a au plus AGE_MAX + 1 âges différents. */
    const Chainon *chainons[AGE_MAX + 1];
    int nb = 0;
    int voir_hommes = (f->genre == 0 || f->genre == 1);
    int voir_femmes = (f->genre == 0 || f->genre == 2);
    unsigned long total = 0, hommes = 0, femmes = 0;
    double max_pourcent = 0.0;
    char chaine[TAILLE_NOMBRE];

    /* 1er passage : remplir le tableau et calculer les totaux */
    for (const Chainon *n = tete; n != NULL; n = n->suivant) {
        chainons[nb++] = n;
        total += somme(n->compteur, f->type, f->genre);
        hommes += somme(n->compteur, f->type, 1);
        femmes += somme(n->compteur, f->type, 2);
    }
    if (total == 0) {
        printf("\n  Aucune victime ne correspond à ces filtres.\n");
        return;
    }
    /* 2e passage : plus grand pourcentage (pour mettre les barres à l'échelle) */
    for (int i = 0; i < nb; i++) {
        double m = voir_hommes ? pourcentage(somme(chainons[i]->compteur, f->type, 1), total) : 0;
        double w = voir_femmes ? pourcentage(somme(chainons[i]->compteur, f->type, 2), total) : 0;
        max_pourcent = (m > max_pourcent) ? m : max_pourcent;
        max_pourcent = (w > max_pourcent) ? w : max_pourcent;
    }

    afficherTitre("Pyramide des âges par genre");
    afficherFiltres(f);
    printf("\n  %s  Âge   %s", COULEUR(GRAS), COULEUR(BLEU));
    alignerDroite("Hommes", DEMI_LARGEUR + 8);
    printf("%s │ %s", COULEUR(NORMAL), COULEUR(MAGENTA));
    alignerGauche("Femmes", DEMI_LARGEUR + 8);
    printf("%s\n", COULEUR(NORMAL));

    /* Affichage du plus âgé (en haut) au plus jeune (en bas) */
    for (int i = nb - 1; i >= 0; i--) {
        double m = pourcentage(somme(chainons[i]->compteur, f->type, 1), total);
        double w = pourcentage(somme(chainons[i]->compteur, f->type, 2), total);
        int long_h = (int)(m / max_pourcent * DEMI_LARGEUR + 0.5);
        int long_f = (int)(w / max_pourcent * DEMI_LARGEUR + 0.5);

        printf("  %5d   ", chainons[i]->age);
        if (voir_hommes) {
            printf("%6.2f%% %s", m, COULEUR(BLEU));
            repeter(" ", DEMI_LARGEUR - long_h);
            repeter("█", long_h);
            printf("%s", COULEUR(NORMAL));
        } else {
            repeter(" ", DEMI_LARGEUR + 8);
        }
        printf(" │ ");
        if (voir_femmes) {
            printf("%s", COULEUR(MAGENTA));
            repeter("█", long_f);
            printf("%s", COULEUR(NORMAL));
            repeter(" ", DEMI_LARGEUR - long_f);
            printf(" %6.2f%%", w);
        }
        printf("\n");
    }

    printf("\n  Total de la sélection : %s victimes", formaterNombre(total, chaine));
    if (voir_hommes && voir_femmes) {
        printf("  (hommes %.1f %%, ", pourcentage(hommes, total));
        printf("femmes %.1f %%)", pourcentage(femmes, total));
    }
    printf("\n");
}

/* ---------------------- Vue 2 : répartition par type ---------------------- */

#define LARGEUR_BARRE 36

static const char *COULEURS_TYPES[NB_TYPES] = { PALE, BLEU, VERT, JAUNE };
static const char *SYMBOLES_TYPES[NB_TYPES] = { " ", "█", "▓", "░" };

static void afficherRepartitionTypes(const Chainon *tete, const Filtres *f)
{
    unsigned long total = 0, max_total_age = 0, par_type[NB_TYPES] = { 0 };
    char chaine[TAILLE_NOMBRE];

    /* 1er passage : totaux (pour les pourcentages et l'échelle des barres) */
    for (const Chainon *n = tete; n != NULL; n = n->suivant) {
        unsigned long s = somme(n->compteur, f->type, f->genre);
        total += s;
        max_total_age = (s > max_total_age) ? s : max_total_age;
        for (int t = 1; t < NB_TYPES; t++) {
            if (f->type == 0 || f->type == t) {
                par_type[t] += somme(n->compteur, t, f->genre);
            }
        }
    }
    if (total == 0) {
        printf("\n  Aucune victime ne correspond à ces filtres.\n");
        return;
    }

    afficherTitre("Répartition par âge et type d'usager");
    afficherFiltres(f);
    printf("  Légende : ");
    for (int t = 1; t < NB_TYPES; t++) {
        printf("%s%s%s%s %s   ", COULEUR(COULEURS_TYPES[t]), SYMBOLES_TYPES[t], SYMBOLES_TYPES[t],
               COULEUR(NORMAL), libelleTypeUsager(t));
    }
    printf("\n  (pourcentages calculés sur l'ensemble de la sélection)\n\n");
    printf("  %s  Âge   Conduct.  Passager    Piéton     Total%s\n", COULEUR(GRAS), COULEUR(NORMAL));
    afficherSeparateur(52 + LARGEUR_BARRE);

    /* 2e passage : une ligne par âge, du plus jeune au plus âgé */
    for (const Chainon *n = tete; n != NULL; n = n->suivant) {
        unsigned long total_age = somme(n->compteur, f->type, f->genre);

        printf("  %5d ", n->age);
        for (int t = 1; t < NB_TYPES; t++) {
            if (f->type == 0 || f->type == t) {
                printf(" %8.2f%%", pourcentage(somme(n->compteur, t, f->genre), total));
            } else {
                printf("         -");
            }
        }
        printf(" %8.2f%%  ", pourcentage(total_age, total));

        /* Barre empilée : longueur ∝ total de cet âge, découpée par type.
         * On arrondit les longueurs cumulées pour que la somme soit exacte. */
        double echelle = (double)LARGEUR_BARRE / (double)max_total_age;
        unsigned long cumul = 0;
        int dessine = 0;
        for (int t = 1; t < NB_TYPES; t++) {
            if (f->type != 0 && f->type != t) {
                continue;
            }
            cumul += somme(n->compteur, t, f->genre);
            int fin = (int)(cumul * echelle + 0.5);
            printf("%s", COULEUR(COULEURS_TYPES[t]));
            repeter(SYMBOLES_TYPES[t], fin - dessine);
            printf("%s", COULEUR(NORMAL));
            dessine = fin;
        }
        printf("\n");
    }
    afficherSeparateur(52 + LARGEUR_BARRE);
    printf("  %sTotal ", COULEUR(GRAS));
    for (int t = 1; t < NB_TYPES; t++) {
        printf(" %8.2f%%", pourcentage(par_type[t], total));
    }
    printf("   100.00%%%s\n", COULEUR(NORMAL));
    printf("\n  Total de la sélection : %s victimes\n", formaterNombre(total, chaine));
}

/* ------------------------------ Menu ------------------------------ */

static int demanderFiltres(Filtres *f)
{
    long valeur;
    printf("\n  Type d'usager : 0 = tous, 1 = conducteurs, 2 = passagers, 3 = piétons\n");
    if (!lireEntier("  Votre choix : ", 0, 3, &valeur)) {
        return 0;
    }
    f->type = (int)valeur;
    printf("  Genre : 0 = tous, 1 = hommes, 2 = femmes\n");
    if (!lireEntier("  Votre choix : ", 0, 2, &valeur)) {
        return 0;
    }
    f->genre = (int)valeur;
    return 1;
}

void modeAges(const char *chemin)
{
    unsigned long inconnus;
    Chainon *tete = charger(chemin, &inconnus);
    Filtres filtres = { 0, 0 };
    char chaine[TAILLE_NOMBRE];

    /* Infos générales */
    unsigned long connus = 0;
    int nb_ages = 0;
    for (const Chainon *n = tete; n != NULL; n = n->suivant) {
        for (int t = 0; t < NB_TYPES; t++) {
            for (int g = 0; g < NB_GENRES; g++) {
                connus += n->compteur[t][g];
            }
        }
        nb_ages++;
    }

    afficherTitre("CRASH TECH — Statistiques par âge");
    printf("  %s victimes d'âge connu, réparties sur %d âges différents", formaterNombre(connus, chaine), nb_ages);
    if (tete != NULL) {
        printf(" (de %d à ", tete->age);
        const Chainon *dernier = tete;
        while (dernier->suivant != NULL) {
            dernier = dernier->suivant;
        }
        printf("%d ans)", dernier->age);
    }
    printf(".\n");
    if (inconnus > 0) {
        printf("  %s%s victime(s) ignorée(s) : année de naissance absente ou incohérente.%s\n",
               COULEUR(PALE), formaterNombre(inconnus, chaine), COULEUR(NORMAL));
    }
    printf("  %sLes victimes dont le type ou le genre n'est pas renseigné sont exclues\n"
           "  des pourcentages.%s\n", COULEUR(PALE), COULEUR(NORMAL));

    if (tete == NULL) {
        printf("  Aucune donnée d'âge exploitable.\n");
        return;
    }

    long choix;
    for (;;) {
        printf("\n");
        afficherFiltres(&filtres);
        printf("  %s1%s. Pyramide des âges par genre\n", COULEUR(CYAN), COULEUR(NORMAL));
        printf("  %s2%s. Répartition par type d'usager\n", COULEUR(CYAN), COULEUR(NORMAL));
        printf("  %s3%s. Modifier les filtres (type d'usager / genre)\n", COULEUR(CYAN), COULEUR(NORMAL));
        printf("  %s0%s. Quitter\n", COULEUR(CYAN), COULEUR(NORMAL));
        if (!lireEntier("  Votre choix : ", 0, 3, &choix) || choix == 0) {
            break;
        }
        if (choix == 1) {
            afficherPyramideGenres(tete, &filtres);
        } else if (choix == 2) {
            afficherRepartitionTypes(tete, &filtres);
        } else if (!demanderFiltres(&filtres)) {
            break;
        }
    }

    libererListe(tete);
    printf("  Au revoir !\n");
}
