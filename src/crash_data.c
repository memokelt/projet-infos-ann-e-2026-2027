/*
 * crash_data.c — Mode CRASH_DATA.
 *
 * Chargement : pour chaque ligne (= une victime)
 *   1. on trouve / crée le nœud de l'accident dans l'AVL (clé année + id) ;
 *   2. on trouve / crée le véhicule dans la liste du nœud ;
 *   3. on ajoute la victime à la liste du véhicule.
 * Optimisation : si la ligne concerne le même accident que la précédente
 * (cas fréquent, surtout dans un fichier trié), on réutilise le nœud
 * précédent sans redescendre dans l'arbre.
 */
#include "crash_data.h"
#include "avl.h"
#include "csv.h"
#include "ui.h"

#include <stdio.h>

static CrashNode *load(const char *path, unsigned long *nb_crashes, unsigned long *nb_lines)
{
    CsvReader reader;
    Record rec;
    CrashNode *root = NULL;
    CrashNode *last = NULL;

    *nb_crashes = 0;
    csv_open(&reader, path);
    while (csv_next(&reader, &rec)) {
        uint64_t key = avl_make_key(rec.year, rec.collision_id);
        CrashNode *crash;

        if (last != NULL && last->key == key) {
            crash = last;
        } else {
            root = avl_insert(root, key, &crash);
            if (crash->vehicles == NULL) {
                (*nb_crashes)++;                 /* nœud qui vient d'être créé */
            }
            last = crash;
        }

        Vehicle *vehicle = vehicle_get_or_add(&crash->vehicles, rec.vehicle_id, rec.purpose);

        Victim victim;
        int age = (int)rec.year - (int)rec.birth_year;
        victim.age = (rec.birth_year == 0 || age < 0 || age >= AGE_UNKNOWN)
                     ? AGE_UNKNOWN : (uint8_t)age;
        victim.gender = rec.gender;
        victim.severity = rec.severity;
        victim.user_type = rec.user_type;
        victim.location = rec.location;
        victim_append(vehicle, &victim);
    }
    *nb_lines = reader.nb_records;
    csv_close(&reader);
    return root;
}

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

/* Affiche le récapitulatif complet d'un accident. */
static void show_crash(const CrashNode *crash)
{
    int year = (int)(crash->key / KEY_FACTOR);
    unsigned long id = (unsigned long)(crash->key % KEY_FACTOR);
    int nb_vehicles = 0, nb_victims = 0;
    int by_severity[5] = { 0 };
    char title[64];

    for (const Vehicle *v = crash->vehicles; v != NULL; v = v->next) {
        nb_vehicles++;
        for (const Victim *p = v->victims; p != NULL; p = p->next) {
            nb_victims++;
            by_severity[(p->severity >= 1 && p->severity <= 4) ? p->severity : 0]++;
        }
    }

    snprintf(title, sizeof title, "Accident n°%08lu de %d", id, year);
    ui_title(title);
    printf("  Clé : %d%08lu   |   %d véhicule(s)   |   %d personne(s) impliquée(s)\n",
           year, id, nb_vehicles, nb_victims);
    printf("  Bilan : %s%d tué(s)%s, %s%d blessé(s) grave(s)%s, %s%d blessé(s) léger(s)%s, "
           "%s%d indemne(s)%s\n",
           COL(RED), by_severity[2], COL(RESET), COL(YELLOW), by_severity[3], COL(RESET),
           COL(CYAN), by_severity[4], COL(RESET), COL(GREEN), by_severity[1], COL(RESET));

    for (const Vehicle *v = crash->vehicles; v != NULL; v = v->next) {
        printf("\n  %s┌─ Véhicule %u%s  —  trajet : %s\n",
               COL(BOLD), v->id, COL(RESET), label_purpose(v->purpose));
        printf("  │  %s", COL(DIM));
        ui_pad("N°", 4);
        ui_pad("Type", 15);
        ui_pad("Place", 17);
        ui_pad("Âge", 9);
        ui_pad("Genre", 15);
        printf("Gravité%s\n", COL(RESET));

        int number = 1;
        for (const Victim *p = v->victims; p != NULL; p = p->next, number++) {
            char text[16];
            printf("  │  ");
            snprintf(text, sizeof text, "%d", number);
            ui_pad(text, 4);
            ui_pad(label_user_type(p->user_type), 15);
            ui_pad(label_location(p->location), 17);
            if (p->age == AGE_UNKNOWN) {
                snprintf(text, sizeof text, "?");
            } else {
                snprintf(text, sizeof text, "%u an%s", p->age, p->age > 1 ? "s" : "");
            }
            ui_pad(text, 9);
            ui_pad(label_gender(p->gender), 15);
            printf("%s%s%s\n", COL(severity_color(p->severity)),
                   label_severity(p->severity), COL(RESET));
        }
        printf("  └─\n");
    }
}

/* Recherche puis affichage, avec message si l'accident n'existe pas. */
static void search_and_show(const CrashNode *root, long year, long id)
{
    const CrashNode *crash = avl_search((CrashNode *)root,
                                        avl_make_key((uint16_t)year, (uint32_t)id));
    if (crash == NULL) {
        printf("\n  %sAucun accident ne correspond à l'année %ld et à l'identifiant %08ld.%s\n",
               COL(YELLOW), year, id, COL(RESET));
    } else {
        show_crash(crash);
    }
}

void crash_data_run(const char *path)
{
    unsigned long nb_crashes, nb_lines;
    char buf[UI_NUM_BUF];
    CrashNode *root = load(path, &nb_crashes, &nb_lines);

    ui_title("CRASH TECH — Recherche d'un accident");
    printf("  %s accidents chargés", ui_num(nb_crashes, buf));
    printf(" (%s personnes impliquées).\n", ui_num(nb_lines, buf));
    printf("  %sHauteur de l'AVL : %d%s\n", COL(DIM), avl_height(root), COL(RESET));

    long choice;
    for (;;) {
        printf("\n  %s1%s. Rechercher un accident (année puis identifiant)\n", COL(CYAN), COL(RESET));
        printf("  %s2%s. Rechercher par clé complète (ex : 200500000001)\n", COL(CYAN), COL(RESET));
        printf("  %s0%s. Quitter\n", COL(CYAN), COL(RESET));
        if (!ui_read_long("  Votre choix : ", 0, 2, &choice) || choice == 0) {
            break;
        }
        long year, id;
        if (choice == 1) {
            if (!ui_read_long("  Année de l'accident : ", 1900, 2100, &year)
                || !ui_read_long("  Identifiant (collision_id, ex : 1 ou 00000001) : ",
                                 0, (long)KEY_FACTOR - 1, &id)) {
                break;
            }
        } else {
            long key;
            if (!ui_read_long("  Clé (12 chiffres : AAAA + identifiant sur 8 chiffres) : ",
                              190000000000L, 210099999999L, &key)) {
                break;
            }
            year = key / (long)KEY_FACTOR;
            id = key % (long)KEY_FACTOR;
        }
        search_and_show(root, year, id);
    }

    avl_free(root);
    printf("  Au revoir !\n");
}
