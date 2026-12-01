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

/* Tableau récapitulatif de toutes les années. */
static void show_summary(const YearStats stats[NB_YEARS])
{
    char buf[UI_NUM_BUF];
    unsigned long total[6] = { 0 };

    ui_title("Récapitulatif 2005 - 2024");
    const char *headers[6] = { "Accidents", "Impliqués", "Tués", "B. graves", "B. légers", "Indemnes" };
    int header_widths[6] = { 12, 12, 11, 12, 12, 12 };
    printf("  %sAnnée", COL(BOLD));
    for (int k = 0; k < 6; k++) {
        ui_pad_left(headers[k], header_widths[k]);
    }
    printf("%s\n", COL(RESET));
    ui_separator(80);

    for (int i = 0; i < NB_YEARS; i++) {
        const YearStats *s = &stats[i];
        unsigned long values[6] = { s->nb_crashes, s->nb_victims, s->severity[2],
                                    s->severity[3], s->severity[4], s->severity[1] };
        printf("  %d", FIRST_YEAR + i);
        int widths[6] = { 12, 12, 11, 12, 12, 12 };
        for (int k = 0; k < 6; k++) {
            ui_pad_left(ui_num(values[k], buf), widths[k]);
            total[k] += values[k];
        }
        printf("\n");
    }
    ui_separator(80);
    printf("  %sTotal", COL(BOLD));
    int widths[6] = { 11, 12, 11, 12, 12, 12 };
    for (int k = 0; k < 6; k++) {
        ui_pad_left(ui_num(total[k], buf), widths[k]);
    }
    printf("%s\n", COL(RESET));
}

/* ------------------- Bonus : meilleure / pire année ------------------- */

#define NB_CRITERIA 7

static const char *CRITERIA_NAMES[NB_CRITERIA] = {
    "Accidents", "Personnes impliquées", "Tués", "Blessés graves",
    "Blessés légers", "Blessés (total)", "Taux de mortalité"
};

/* Valeur d'un critère pour une année (plus c'est grand, pire c'est). */
static double criterion_value(const YearStats *s, int criterion)
{
    switch (criterion) {
    case 0: return s->nb_crashes;
    case 1: return s->nb_victims;
    case 2: return s->severity[2];
    case 3: return s->severity[3];
    case 4: return s->severity[4];
    case 5: return (double)s->severity[3] + s->severity[4];
    default: return ui_percent(s->severity[2], s->nb_victims);
    }
}

static void print_criterion_value(double value, int criterion)
{
    char buf[UI_NUM_BUF];
    char text[UI_NUM_BUF + 4];
    if (criterion == NB_CRITERIA - 1) {
        snprintf(text, sizeof text, "%.2f %%", value);
    } else {
        snprintf(text, sizeof text, "%s", ui_num((unsigned long)value, buf));
    }
    ui_pad_left(text, 10);
}

static void show_best_worst(const YearStats stats[NB_YEARS])
{
    ui_title("Meilleures et pires années");
    printf("  %sCritère                 Meilleure année          Pire année%s\n",
           COL(BOLD), COL(RESET));
    ui_separator(68);

    for (int c = 0; c < NB_CRITERIA; c++) {
        int best = -1, worst = -1;
        for (int i = 0; i < NB_YEARS; i++) {
            if (stats[i].nb_victims == 0) {
                continue;                        /* année absente du fichier */
            }
            double v = criterion_value(&stats[i], c);
            if (best < 0 || v < criterion_value(&stats[best], c)) {
                best = i;
            }
            if (worst < 0 || v > criterion_value(&stats[worst], c)) {
                worst = i;
            }
        }
        printf("  ");
        ui_pad(CRITERIA_NAMES[c], 22);
        printf("%s  %d ", COL(GREEN), FIRST_YEAR + best);
        print_criterion_value(criterion_value(&stats[best], c), c);
        printf("%s     %s%d ", COL(RESET), COL(RED), FIRST_YEAR + worst);
        print_criterion_value(criterion_value(&stats[worst], c), c);
        printf("%s\n", COL(RESET));
    }
    printf("\n  %s(meilleure = valeur la plus faible, pire = la plus élevée ;\n"
           "   seules les années présentes dans le fichier sont comparées)%s\n",
           COL(DIM), COL(RESET));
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
        printf("  %s2%s. Tableau récapitulatif de toutes les années\n", COL(CYAN), COL(RESET));
        printf("  %s3%s. Meilleures et pires années (bonus)\n", COL(CYAN), COL(RESET));
        printf("  %s0%s. Quitter\n", COL(CYAN), COL(RESET));
        if (!ui_read_long("  Votre choix : ", 0, 3, &choice) || choice == 0) {
            break;
        }
        if (choice == 1) {
            long year;
            if (!ui_read_long("  Année (2005-2024) : ", FIRST_YEAR, LAST_YEAR, &year)) {
                break;
            }
            show_year(stats, (int)year);
        } else if (choice == 2) {
            show_summary(stats);
        } else {
            show_best_worst(stats);
        }
    }
    printf("  Au revoir !\n");
}
