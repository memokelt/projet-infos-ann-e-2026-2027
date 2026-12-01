/*
 * main.c — Point d'entrée de Crash Tech.
 *
 * Utilisation : ./crashTech <MODE> <fichier.csv>
 * Modes : YEAR_DATA, AGE_DATA, CRASH_DATA, PLACE_DU_MORT (bonus)
 */
#include "age_data.h"
#include "crash_data.h"
#include "place_data.h"
#include "ui.h"
#include "year_data.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Association nom du mode -> fonction à lancer. */
typedef struct {
    const char *name;
    void (*run)(const char *path);
    const char *description;
} Mode;

static const Mode MODES[] = {
    { "YEAR_DATA",     year_data_run,  "statistiques par année (tableau statique)" },
    { "AGE_DATA",      age_data_run,   "pyramide des âges (liste chaînée)" },
    { "CRASH_DATA",    crash_data_run, "recherche d'un accident (AVL)" },
    { "PLACE_DU_MORT", place_data_run, "décès à la place du passager avant (bonus)" },
};
#define NB_MODES (sizeof MODES / sizeof MODES[0])

static void print_usage(const char *program)
{
    fprintf(stderr, "Utilisation : %s <MODE> <fichier.csv>\n\nModes disponibles :\n", program);
    for (size_t i = 0; i < NB_MODES; i++) {
        fprintf(stderr, "  %-14s %s\n", MODES[i].name, MODES[i].description);
    }
    fprintf(stderr, "\nExemple : %s YEAR_DATA data/small_sorted.csv\n", program);
}

int main(int argc, char *argv[])
{
    ui_init();

    if (argc != 3) {
        print_usage(argv[0]);
        fatal_error("2 arguments attendus (mode et fichier), %d reçu(s)", argc - 1);
    }

    for (size_t i = 0; i < NB_MODES; i++) {
        if (strcmp(argv[1], MODES[i].name) == 0) {
            MODES[i].run(argv[2]);
            return EXIT_SUCCESS;
        }
    }

    print_usage(argv[0]);
    fatal_error("mode inconnu '%s'", argv[1]);
    return EXIT_FAILURE;   /* jamais atteint */
}
