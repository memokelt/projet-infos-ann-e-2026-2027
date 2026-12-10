/*
 * main.c — Point d'entrée de Crash Tech.
 *
 * Utilisation : ./crashTech <MODE> <fichier.csv>
 * Modes : YEAR_DATA, AGE_DATA, CRASH_DATA
 */
#include "age_data.h"
#include "crash_data.h"
#include "ui.h"
#include "year_data.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Affiche comment utiliser le programme. */
static void afficherAide(const char *programme)
{
    fprintf(stderr, "Utilisation : %s <MODE> <fichier.csv>\n\n", programme);
    fprintf(stderr, "Modes disponibles :\n");
    fprintf(stderr, "  YEAR_DATA   statistiques par année (tableau statique)\n");
    fprintf(stderr, "  AGE_DATA    pyramide des âges (liste chaînée)\n");
    fprintf(stderr, "  CRASH_DATA  recherche d'un accident (AVL)\n\n");
    fprintf(stderr, "Exemple : %s YEAR_DATA data/small_sorted.csv\n", programme);
}

int main(int argc, char *argv[])
{
    ui_init();

    /* Il faut exactement 2 arguments : le mode et le fichier */
    if (argc != 3) {
        afficherAide(argv[0]);
        fatal_error("2 arguments attendus (mode et fichier), %d reçu(s)", argc - 1);
    }

    /* On lance le mode demandé (strcmp renvoie 0 si les chaînes sont égales) */
    if (strcmp(argv[1], "YEAR_DATA") == 0) {
        year_data_run(argv[2]);
    } else if (strcmp(argv[1], "AGE_DATA") == 0) {
        age_data_run(argv[2]);
    } else if (strcmp(argv[1], "CRASH_DATA") == 0) {
        crash_data_run(argv[2]);
    } else {
        afficherAide(argv[0]);
        fatal_error("mode inconnu '%s'", argv[1]);
    }

    return 0;
}
