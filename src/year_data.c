/*
 * year_data.c — Mode YEAR_DATA.
 *
 * Les statistiques sont stockées dans un tableau statique de NB_YEARS cases
 * (une case par année, indice = année - FIRST_YEAR).
 *
 * Pour compter les accidents DISTINCTS d'une année (une ligne = une victime,
 * donc un accident apparaît sur plusieurs lignes), on utilise pendant le
 * chargement un tableau de bits par année : le bit n°collision_id passe à 1
 * la première fois que l'accident est rencontré. Cela marche que le fichier
 * soit trié ou mélangé, et ne coûte que 1 bit par identifiant
 * (~11 Ko par année pour le gros fichier). Ces tableaux sont libérés juste
 * après le chargement.
 */
#include "year_data.h"
#include "csv.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Tableau de bits qui s'agrandit automatiquement. */
typedef struct {
    uint8_t *bits;
    uint32_t size;      /* taille en octets */
} BitSet;

/* Met le bit index à 1. Renvoie l'ancienne valeur du bit (1 = déjà vu). */
static int bitset_test_and_set(BitSet *set, uint32_t index)
{
    uint32_t byte = index / 8;

    if (byte >= set->size) {
        uint32_t new_size = (set->size > 0) ? set->size : 1024;
        while (new_size <= byte) {
            new_size *= 2;
        }
        uint8_t *tmp = realloc(set->bits, new_size);
        if (tmp == NULL) {
            fatal_error("mémoire insuffisante pendant le comptage des accidents");
        }
        memset(tmp + set->size, 0, new_size - set->size);
        set->bits = tmp;
        set->size = new_size;
    }

    uint8_t mask = (uint8_t)(1u << (index % 8));
    int already_seen = (set->bits[byte] & mask) != 0;
    set->bits[byte] |= mask;
    return already_seen;
}

/* Remplit stats[] à partir du fichier. Renvoie le nombre de lignes ignorées
 * (années hors de [FIRST_YEAR ; LAST_YEAR]). */
static unsigned long load(const char *path, YearStats stats[NB_YEARS])
{
    CsvReader reader;
    Record rec;
    BitSet seen[NB_YEARS];
    unsigned long ignored = 0;

    memset(stats, 0, NB_YEARS * sizeof(YearStats));
    memset(seen, 0, sizeof seen);

    csv_open(&reader, path);
    while (csv_next(&reader, &rec)) {
        if (rec.year < FIRST_YEAR || rec.year > LAST_YEAR) {
            ignored++;
            continue;
        }
        YearStats *year = &stats[rec.year - FIRST_YEAR];
        int sev = (rec.severity >= 1 && rec.severity <= 4) ? rec.severity : 0;

        year->nb_victims++;
        year->severity[sev]++;
        if (!bitset_test_and_set(&seen[rec.year - FIRST_YEAR], rec.collision_id)) {
            year->nb_crashes++;
        }
    }
    csv_close(&reader);

    for (int i = 0; i < NB_YEARS; i++) {
        free(seen[i].bits);
    }
    return ignored;
}

/* Ordre d'affichage des gravités (de la plus grave à la moins grave). */
static const int SEVERITY_ORDER[NB_SEVERITIES] = { 2, 3, 4, 1, 0 };

static const char *severity_color(int code)
{
    switch (code) {
    case 2: return RED;
    case 3: return YELLOW;
    case 4: return CYAN;
    case 1: return GREEN;
    default: return DIM;
    }
}

/* Détail d'une année. */
static void show_year(const YearStats stats[NB_YEARS], int year)
{
    const YearStats *s = &stats[year - FIRST_YEAR];
    char buf[UI_NUM_BUF];
    char title[64];

    snprintf(title, sizeof title, "Statistiques de l'année %d", year);
    ui_title(title);

    if (s->nb_victims == 0) {
        printf("  Aucune donnée pour l'année %d dans ce fichier.\n", year);
        return;
    }

    printf("  Nombre d'accidents      : %s%s%s\n", COL(BOLD), ui_num(s->nb_crashes, buf), COL(RESET));
    printf("  Personnes impliquées    : %s", ui_num(s->nb_victims, buf));
    printf("  (%.2f par accident)\n\n", (double)s->nb_victims / s->nb_crashes);

    printf("  %sGravité              Nombre       %%%s\n", COL(BOLD), COL(RESET));
    ui_separator(62);
    for (int i = 0; i < NB_SEVERITIES; i++) {
        int code = SEVERITY_ORDER[i];
        if (code == 0 && s->severity[0] == 0) {
            continue;                    /* pas de « non renseigné » à afficher */
        }
        double pct = ui_percent(s->severity[code], s->nb_victims);
        printf("  ");
        ui_pad(label_severity(code), 17);
        ui_pad_left(ui_num(s->severity[code], buf), 10);
        printf("  %6.2f %%  %s", pct, COL(severity_color(code)));
        ui_repeat("█", (int)(pct / 2.5 + 0.5));      /* 40 caractères = 100 % */
        printf("%s\n", COL(RESET));
    }
    unsigned long injured = (unsigned long)s->severity[3] + s->severity[4];
    printf("\n  Total des blessés : %s", ui_num(injured, buf));
    printf("   |   Taux de mortalité : %.2f %% des personnes impliquées\n",
           ui_percent(s->severity[2], s->nb_victims));
}

/* Point d'entrée du mode YEAR_DATA. */
void year_data_run(const char *path)
{
    YearStats stats[NB_YEARS];          /* tableau statique : 1 case = 1 année */
    char buf[UI_NUM_BUF];

    unsigned long ignored = load(path, stats);

    unsigned long total = 0;
    for (int i = 0; i < NB_YEARS; i++) {
        total += stats[i].nb_victims;
    }
    if (total == 0) {
        fatal_error("aucune ligne du fichier '%s' ne concerne les années %d à %d",
                    path, FIRST_YEAR, LAST_YEAR);
    }

    ui_title("CRASH TECH — Statistiques par année");
    printf("  %s lignes chargées depuis '%s'.\n", ui_num(total, buf), path);
    if (ignored > 0) {
        printf("  %sAttention : %s ligne(s) ignorée(s) (année hors de %d-%d).%s\n",
               COL(YELLOW), ui_num(ignored, buf), FIRST_YEAR, LAST_YEAR, COL(RESET));
    }

    long choice;
    for (;;) {
        printf("\n  %s1%s. Consulter une année\n", COL(CYAN), COL(RESET));
        printf("  %s0%s. Quitter\n", COL(CYAN), COL(RESET));
        if (!ui_read_long("  Votre choix : ", 0, 1, &choice) || choice == 0) {
            break;
        }
        long year;
        if (!ui_read_long("  Année (2005-2024) : ", FIRST_YEAR, LAST_YEAR, &year)) {
            break;
        }
        show_year(stats, (int)year);
    }
    printf("  Au revoir !\n");
}
