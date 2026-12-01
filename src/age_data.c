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
#include <string.h>

/* Filtres choisis par l'utilisateur (0 = tous). */
typedef struct {
    int type;     /* 0, 1 conducteur, 2 passager, 3 piéton */
    int gender;   /* 0, 1 masculin, 2 féminin */
    int width;    /* largeur des tranches d'âge en années (1 = âge par âge) */
} Filters;

/* Regroupement de plusieurs âges consécutifs (tranche). */
typedef struct {
    int      age_min;
    int      age_max;
    uint32_t count[NB_TYPES][NB_GENDERS];
} Bucket;

/* ----------------------------- Liste chaînée ----------------------------- */

/* Renvoie le chaînon de l'âge demandé, en le créant à la bonne place
 * s'il n'existe pas encore (la liste reste triée). */
static AgeNode *list_get_or_insert(AgeNode **head, uint8_t age)
{
    AgeNode **link = head;                 /* pointeur sur le pointeur à modifier */

    while (*link != NULL && (*link)->age < age) {
        link = &(*link)->next;
    }
    if (*link != NULL && (*link)->age == age) {
        return *link;                      /* déjà présent */
    }
    AgeNode *node = xcalloc(1, sizeof *node);   /* compteurs à 0 */
    node->age = age;
    node->next = *link;
    *link = node;
    return node;
}

static void list_free(AgeNode *head)
{
    while (head != NULL) {
        AgeNode *next = head->next;
        free(head);
        head = next;
    }
}

/* Lit le fichier et construit la liste. *unknown reçoit le nombre de
 * victimes dont l'âge n'a pas pu être calculé. */
static AgeNode *load(const char *path, unsigned long *unknown)
{
    CsvReader reader;
    Record rec;
    AgeNode *head = NULL;

    *unknown = 0;
    csv_open(&reader, path);
    while (csv_next(&reader, &rec)) {
        int age = (int)rec.year - (int)rec.birth_year;
        if (rec.birth_year == 0 || age < 0 || age > AGE_MAX) {
            (*unknown)++;
            continue;
        }
        int type = (rec.user_type >= 1 && rec.user_type <= 3) ? rec.user_type : 0;
        int gender = (rec.gender == 1 || rec.gender == 2) ? rec.gender : 0;

        AgeNode *node = list_get_or_insert(&head, (uint8_t)age);
        node->count[type][gender]++;
    }
    csv_close(&reader);
    return head;
}

/* ------------------------------ Calculs ------------------------------ */

/* Somme des compteurs qui respectent les filtres type/genre
 * (0 = toutes les valeurs connues, les « non renseignés » sont exclus). */
static unsigned long sum(const uint32_t count[NB_TYPES][NB_GENDERS], int type, int gender)
{
    unsigned long total = 0;
    for (int t = 1; t < NB_TYPES; t++) {
        for (int g = 1; g < NB_GENDERS; g++) {
            if ((type == 0 || t == type) && (gender == 0 || g == gender)) {
                total += count[t][g];
            }
        }
    }
    return total;
}

/* Regroupe la liste en tranches de width années dans buckets[].
 * Renvoie le nombre de tranches. */
static int make_buckets(const AgeNode *head, int width, Bucket buckets[AGE_MAX + 1])
{
    int nb = 0;
    const AgeNode *node = head;

    while (node != NULL) {
        Bucket *b = &buckets[nb++];
        b->age_min = (node->age / width) * width;
        b->age_max = b->age_min + width - 1;
        if (b->age_max > AGE_MAX) {
            b->age_max = AGE_MAX;          /* dernière tranche tronquée */
        }
        memset(b->count, 0, sizeof b->count);

        while (node != NULL && node->age <= b->age_max) {
            for (int t = 0; t < NB_TYPES; t++) {
                for (int g = 0; g < NB_GENDERS; g++) {
                    b->count[t][g] += node->count[t][g];
                }
            }
            node = node->next;
        }
    }
    return nb;
}

static void bucket_label(const Bucket *b, char *text, size_t size)
{
    if (b->age_min == b->age_max) {
        snprintf(text, size, "%d", b->age_min);
    } else {
        snprintf(text, size, "%d-%d", b->age_min, b->age_max);
    }
}

static void print_filters(const Filters *f)
{
    printf("  Filtres : type = %s%s%s, genre = %s%s%s, tranches de %d an(s)\n",
           COL(BOLD), f->type ? label_user_type(f->type) : "Tous", COL(RESET),
           COL(BOLD), f->gender ? label_gender(f->gender) : "Tous", COL(RESET),
           f->width);
}

/* ------------------------- Vue 1 : pyramide par genre ------------------------- */

#define HALF_WIDTH 28   /* largeur maximale d'une demi-barre */

static void show_gender_pyramid(const AgeNode *head, const Filters *f)
{
    Bucket buckets[AGE_MAX + 1];
    int nb = make_buckets(head, f->width, buckets);
    int show_men = (f->gender == 0 || f->gender == 1);
    int show_women = (f->gender == 0 || f->gender == 2);
    unsigned long total = 0;
    double max_pct = 0.0;
    char buf[UI_NUM_BUF];

    /* 1er passage : total de la sélection (pour les pourcentages) */
    for (int i = 0; i < nb; i++) {
        total += sum(buckets[i].count, f->type, f->gender);
    }
    if (total == 0) {
        printf("\n  Aucune victime ne correspond à ces filtres.\n");
        return;
    }
    /* 2e passage : plus grand pourcentage (pour mettre les barres à l'échelle) */
    for (int i = 0; i < nb; i++) {
        double m = show_men ? ui_percent(sum(buckets[i].count, f->type, 1), total) : 0;
        double w = show_women ? ui_percent(sum(buckets[i].count, f->type, 2), total) : 0;
        max_pct = (m > max_pct) ? m : max_pct;
        max_pct = (w > max_pct) ? w : max_pct;
    }

    ui_title("Pyramide des âges par genre");
    print_filters(f);
    printf("\n  %s       Âge   %s", COL(BOLD), COL(BLUE));
    ui_pad_left("Hommes", HALF_WIDTH + 8);
    printf("%s │ %s", COL(RESET), COL(MAGENTA));
    ui_pad("Femmes", HALF_WIDTH + 8);
    printf("%s\n", COL(RESET));

    /* Affichage du plus âgé (en haut) au plus jeune (en bas) */
    for (int i = nb - 1; i >= 0; i--) {
        char label[16];
        bucket_label(&buckets[i], label, sizeof label);
        double m = ui_percent(sum(buckets[i].count, f->type, 1), total);
        double w = ui_percent(sum(buckets[i].count, f->type, 2), total);
        int len_m = (int)(m / max_pct * HALF_WIDTH + 0.5);
        int len_w = (int)(w / max_pct * HALF_WIDTH + 0.5);

        printf("  ");
        ui_pad_left(label, 9);
        printf("   ");
        if (show_men) {
            printf("%6.2f%% %s", m, COL(BLUE));
            ui_repeat(" ", HALF_WIDTH - len_m);
            ui_repeat("█", len_m);
            printf("%s", COL(RESET));
        } else {
            ui_repeat(" ", HALF_WIDTH + 8);
        }
        printf(" │ ");
        if (show_women) {
            printf("%s", COL(MAGENTA));
            ui_repeat("█", len_w);
            printf("%s", COL(RESET));
            ui_repeat(" ", HALF_WIDTH - len_w);
            printf(" %6.2f%%", w);
        }
        printf("\n");
    }

    unsigned long men = 0, women = 0;
    for (int i = 0; i < nb; i++) {
        men += sum(buckets[i].count, f->type, 1);
        women += sum(buckets[i].count, f->type, 2);
    }
    printf("\n  Total de la sélection : %s victimes", ui_num(total, buf));
    if (show_men && show_women) {
        printf("  (hommes %.1f %%, ", ui_percent(men, total));
        printf("femmes %.1f %%)", ui_percent(women, total));
    }
    printf("\n");
}

/* ---------------------- Vue 2 : répartition par type ---------------------- */

#define BAR_WIDTH 36

static const char *TYPE_COLORS[NB_TYPES] = { DIM, BLUE, GREEN, YELLOW };
static const char *TYPE_GLYPHS[NB_TYPES] = { " ", "█", "▓", "░" };

static void show_type_distribution(const AgeNode *head, const Filters *f)
{
    Bucket buckets[AGE_MAX + 1];
    int nb = make_buckets(head, f->width, buckets);
    unsigned long total = 0, max_bucket = 0, per_type[NB_TYPES] = { 0 };
    char buf[UI_NUM_BUF];

    for (int i = 0; i < nb; i++) {
        unsigned long s = sum(buckets[i].count, f->type, f->gender);
        total += s;
        max_bucket = (s > max_bucket) ? s : max_bucket;
        for (int t = 1; t < NB_TYPES; t++) {
            if (f->type == 0 || f->type == t) {
                per_type[t] += sum(buckets[i].count, t, f->gender);
            }
        }
    }
    if (total == 0) {
        printf("\n  Aucune victime ne correspond à ces filtres.\n");
        return;
    }

    ui_title("Répartition par âge et type d'usager");
    print_filters(f);
    printf("  Légende : ");
    for (int t = 1; t < NB_TYPES; t++) {
        printf("%s%s%s%s %s   ", COL(TYPE_COLORS[t]), TYPE_GLYPHS[t], TYPE_GLYPHS[t],
               COL(RESET), label_user_type(t));
    }
    printf("\n  (pourcentages calculés sur l'ensemble de la sélection)\n\n");
    printf("  %s      Âge   Conduct.  Passager    Piéton     Total%s\n", COL(BOLD), COL(RESET));
    ui_separator(56 + BAR_WIDTH);

    for (int i = 0; i < nb; i++) {
        char label[16];
        unsigned long bucket_total = sum(buckets[i].count, f->type, f->gender);
        bucket_label(&buckets[i], label, sizeof label);

        printf("  ");
        ui_pad_left(label, 9);
        printf(" ");
        for (int t = 1; t < NB_TYPES; t++) {
            if (f->type == 0 || f->type == t) {
                printf(" %8.2f%%", ui_percent(sum(buckets[i].count, t, f->gender), total));
            } else {
                printf("         -");
            }
        }
        printf(" %8.2f%%  ", ui_percent(bucket_total, total));

        /* Barre empilée : longueur ∝ total de la tranche, découpée par type.
         * On arrondit les longueurs cumulées pour que la somme soit exacte. */
        double scale = (double)BAR_WIDTH / (double)max_bucket;
        unsigned long cumul = 0;
        int drawn = 0;
        for (int t = 1; t < NB_TYPES; t++) {
            if (f->type != 0 && f->type != t) {
                continue;
            }
            cumul += sum(buckets[i].count, t, f->gender);
            int end = (int)(cumul * scale + 0.5);
            printf("%s", COL(TYPE_COLORS[t]));
            ui_repeat(TYPE_GLYPHS[t], end - drawn);
            printf("%s", COL(RESET));
            drawn = end;
        }
        printf("\n");
    }
    ui_separator(56 + BAR_WIDTH);
    printf("  %s    Total ", COL(BOLD));
    for (int t = 1; t < NB_TYPES; t++) {
        printf(" %8.2f%%", ui_percent(per_type[t], total));
    }
    printf("   100.00%%%s\n", COL(RESET));
    printf("\n  Total de la sélection : %s victimes\n", ui_num(total, buf));
}

/* ------------------------------ Menu ------------------------------ */

static int ask_filters(Filters *f)
{
    long value;
    printf("\n  Type d'usager : 0 = tous, 1 = conducteurs, 2 = passagers, 3 = piétons\n");
    if (!ui_read_long("  Votre choix : ", 0, 3, &value)) {
        return 0;
    }
    f->type = (int)value;
    printf("  Genre : 0 = tous, 1 = hommes, 2 = femmes\n");
    if (!ui_read_long("  Votre choix : ", 0, 2, &value)) {
        return 0;
    }
    f->gender = (int)value;
    return 1;
}

void age_data_run(const char *path)
{
    unsigned long unknown;
    AgeNode *head = load(path, &unknown);
    Filters filters = { 0, 0, 1 };
    char buf[UI_NUM_BUF];

    /* Infos générales */
    unsigned long known = 0;
    int nb_ages = 0;
    for (const AgeNode *n = head; n != NULL; n = n->next) {
        for (int t = 0; t < NB_TYPES; t++) {
            for (int g = 0; g < NB_GENDERS; g++) {
                known += n->count[t][g];
            }
        }
        nb_ages++;
    }

    ui_title("CRASH TECH — Statistiques par âge");
    printf("  %s victimes d'âge connu, réparties sur %d âges différents", ui_num(known, buf), nb_ages);
    if (head != NULL) {
        printf(" (de %d à ", head->age);
        const AgeNode *last = head;
        while (last->next != NULL) {
            last = last->next;
        }
        printf("%d ans)", last->age);
    }
    printf(".\n");
    if (unknown > 0) {
        printf("  %s%s victime(s) ignorée(s) : année de naissance absente ou incohérente.%s\n",
               COL(DIM), ui_num(unknown, buf), COL(RESET));
    }
    printf("  %sLes victimes dont le type ou le genre n'est pas renseigné sont exclues\n"
           "  des pourcentages.%s\n", COL(DIM), COL(RESET));

    if (head == NULL) {
        printf("  Aucune donnée d'âge exploitable.\n");
        return;
    }

    long choice;
    for (;;) {
        printf("\n");
        print_filters(&filters);
        printf("  %s1%s. Pyramide des âges par genre\n", COL(CYAN), COL(RESET));
        printf("  %s2%s. Répartition par type d'usager\n", COL(CYAN), COL(RESET));
        printf("  %s3%s. Modifier les filtres (type d'usager / genre)\n", COL(CYAN), COL(RESET));
        printf("  %s4%s. Modifier la largeur des tranches d'âge (bonus)\n", COL(CYAN), COL(RESET));
        printf("  %s0%s. Quitter\n", COL(CYAN), COL(RESET));
        if (!ui_read_long("  Votre choix : ", 0, 4, &choice) || choice == 0) {
            break;
        }
        if (choice == 1) {
            show_gender_pyramid(head, &filters);
        } else if (choice == 2) {
            show_type_distribution(head, &filters);
        } else if (choice == 3) {
            if (!ask_filters(&filters)) {
                break;
            }
        } else {
            long width;
            if (!ui_read_long("  Largeur des tranches en années (1 = âge par âge, ex : 5 ou 10) : ",
                              1, AGE_MAX + 1, &width)) {
                break;
            }
            filters.width = (int)width;
        }
    }

    list_free(head);
    printf("  Au revoir !\n");
}
