/*
 * place_data.c — Mode bonus PLACE_DU_MORT.
 *
 * Calcule, pour chaque place (location), le nombre de personnes impliquées
 * et le nombre de personnes tuées, puis répond à la question du sujet :
 * quel pourcentage des personnes tuées était à la place du passager avant ?
 */
#include "place_data.h"
#include "csv.h"
#include "ui.h"

#include <stdint.h>
#include <stdio.h>

#define LOCATION_FRONT_PASSENGER 2
#define SEVERITY_KILLED 2

void place_data_run(const char *path)
{
    uint32_t involved[NB_LOCATIONS] = { 0 };
    uint32_t killed[NB_LOCATIONS] = { 0 };
    unsigned long total_involved = 0, total_killed = 0;
    CsvReader reader;
    Record rec;
    char buf[UI_NUM_BUF];

    csv_open(&reader, path);
    while (csv_next(&reader, &rec)) {
        int place = (rec.location >= 0 && rec.location <= 10) ? rec.location : NB_LOCATIONS - 1;
        involved[place]++;
        total_involved++;
        if (rec.severity == SEVERITY_KILLED) {
            killed[place]++;
            total_killed++;
        }
    }
    csv_close(&reader);

    ui_title("CRASH TECH — La place du mort");
    if (total_killed == 0) {
        printf("  Aucune personne tuée dans ce fichier.\n");
        return;
    }

    double pct = ui_percent(killed[LOCATION_FRONT_PASSENGER], total_killed);
    printf("  Sur %s%s personnes tuées%s, ", COL(BOLD), ui_num(total_killed, buf), COL(RESET));
    printf("%s%s%s étaient à la place du passager avant,\n",
           COL(BOLD), ui_num(killed[LOCATION_FRONT_PASSENGER], buf), COL(RESET));
    printf("  soit %s%.2f %%%s des personnes tuées.\n\n", COL(RED), pct, COL(RESET));

    printf("  %sPlace                Impliqués       Tués   %% des tués   Mortalité%s\n",
           COL(BOLD), COL(RESET));
    ui_separator(92);
    for (int place = 1; place <= NB_LOCATIONS; place++) {
        int i = place % NB_LOCATIONS;    /* affiche 1..11 puis 0 (non renseignée) */
        if (i == NB_LOCATIONS - 1) {
            continue;                    /* fusionnée avec 0 ci-dessous */
        }
        unsigned long inv = involved[i], kil = killed[i];
        if (i == 0) {
            inv += involved[NB_LOCATIONS - 1];
            kil += killed[NB_LOCATIONS - 1];
        }
        if (inv == 0) {
            continue;
        }
        double share = ui_percent(kil, total_killed);
        printf("  %s", i == LOCATION_FRONT_PASSENGER ? COL(RED) : "");
        ui_pad(label_location(i), 18);
        ui_pad_left(ui_num(inv, buf), 12);
        ui_pad_left(ui_num(kil, buf), 11);
        printf("   %8.2f %%   %7.2f %%  ", share, ui_percent(kil, inv));
        ui_repeat("█", (int)(share / 2.5 + 0.5));
        printf("%s\n", COL(RESET));
    }
    ui_separator(92);
    printf("  %sMortalité = part des personnes tuées parmi celles qui occupaient cette place.%s\n",
           COL(DIM), COL(RESET));
}
