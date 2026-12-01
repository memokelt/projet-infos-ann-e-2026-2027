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

int ui_color = 0;

/* Active les couleurs seulement si stdout est un terminal
 * et si la variable d'environnement NO_COLOR n'est pas définie. */
void ui_init(void)
{
    ui_color = isatty(STDOUT_FILENO) && getenv("NO_COLOR") == NULL;
}

/* Affiche un message d'erreur explicite sur stderr puis arrête le programme.
 * (Le sujet n'impose pas de libérer la mémoire en cas d'erreur.) */
void fatal_error(const char *format, ...)
{
    va_list args;
    fflush(stdout);
    fprintf(stderr, "%sErreur : %s", COL(RED), COL(RESET));
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

/* calloc qui ne renvoie jamais NULL : arrêt propre si la mémoire manque. */
void *xcalloc(size_t count, size_t size)
{
    void *ptr = calloc(count, size);
    if (ptr == NULL) {
        fatal_error("mémoire insuffisante (allocation de %zu octets impossible)",
                    count * size);
    }
    return ptr;
}

/*
 * Lit un entier compris entre min et max au clavier.
 * Redemande tant que la saisie est invalide.
 * Renvoie 1 si une valeur a été lue, 0 si l'entrée standard est fermée (EOF).
 */
int ui_read_long(const char *prompt, long min, long max, long *out)
{
    char buffer[64];

    for (;;) {
        printf("%s%s%s", COL(BOLD), prompt, COL(RESET));
        fflush(stdout);

        if (fgets(buffer, sizeof buffer, stdin) == NULL) {
            printf("\n");
            return 0;                                   /* EOF : on quitte */
        }
        /* Ligne trop longue : on vide le reste pour ne pas la relire ensuite */
        if (strchr(buffer, '\n') == NULL && !feof(stdin)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {
            }
            printf("%s  Saisie trop longue.%s\n", COL(RED), COL(RESET));
            continue;
        }

        char *end;
        errno = 0;
        long value = strtol(buffer, &end, 10);
        int no_digit = (end == buffer);
        while (isspace((unsigned char)*end)) {
            end++;
        }

        if (no_digit || *end != '\0' || errno == ERANGE) {
            printf("%s  Saisie invalide : entrez un nombre entier.%s\n", COL(RED), COL(RESET));
        } else if (value < min || value > max) {
            printf("%s  Valeur hors limites (entre %ld et %ld).%s\n",
                   COL(RED), min, max, COL(RESET));
        } else {
            *out = value;
            return 1;
        }
    }
}

/* Nombre de caractères affichés d'une chaîne UTF-8
 * (on ne compte pas les octets de continuation 10xxxxxx). */
static int utf8_width(const char *text)
{
    int width = 0;
    for (; *text != '\0'; text++) {
        if (((unsigned char)*text & 0xC0) != 0x80) {
            width++;
        }
    }
    return width;
}

/* Affiche text aligné à gauche sur width colonnes (gère les accents). */
void ui_pad(const char *text, int width)
{
    printf("%s", text);
    for (int i = utf8_width(text); i < width; i++) {
        putchar(' ');
    }
}

/* Affiche text aligné à droite sur width colonnes. */
void ui_pad_left(const char *text, int width)
{
    for (int i = utf8_width(text); i < width; i++) {
        putchar(' ');
    }
    printf("%s", text);
}

/* Affiche count fois le motif glyph (qui peut être un caractère UTF-8). */
void ui_repeat(const char *glyph, int count)
{
    for (int i = 0; i < count; i++) {
        fputs(glyph, stdout);
    }
}

void ui_separator(int width)
{
    printf("%s", COL(DIM));
    ui_repeat("─", width);
    printf("%s\n", COL(RESET));
}

/* Affiche un titre encadré. */
void ui_title(const char *title)
{
    const int width = 62;
    printf("\n%s╔", COL(CYAN));
    ui_repeat("═", width);
    printf("╗\n║  %s", COL(BOLD));
    ui_pad(title, width - 2);
    printf("%s%s║\n╚", COL(RESET), COL(CYAN));
    ui_repeat("═", width);
    printf("╝%s\n", COL(RESET));
}

/* Écrit value avec des espaces entre les milliers (ex : 1 286 097). */
const char *ui_num(unsigned long value, char *buffer)
{
    char digits[UI_NUM_BUF];
    int len = snprintf(digits, sizeof digits, "%lu", value);
    int pos = 0;

    for (int i = 0; i < len; i++) {
        if (i > 0 && (len - i) % 3 == 0) {
            buffer[pos++] = ' ';
        }
        buffer[pos++] = digits[i];
    }
    buffer[pos] = '\0';
    return buffer;
}

/* Pourcentage sans risque de division par zéro. */
double ui_percent(unsigned long part, unsigned long total)
{
    return total == 0 ? 0.0 : 100.0 * (double)part / (double)total;
}

/* ------------------------- Libellés ------------------------- */

const char *label_severity(int code)
{
    switch (code) {
    case 1: return "Indemne";
    case 2: return "Tué";
    case 3: return "Blessé grave";
    case 4: return "Blessé léger";
    default: return "Non renseigné";
    }
}

const char *label_user_type(int code)
{
    switch (code) {
    case 1: return "Conducteur";
    case 2: return "Passager";
    case 3: return "Piéton";
    default: return "Non renseigné";
    }
}

const char *label_gender(int code)
{
    switch (code) {
    case 1: return "Masculin";
    case 2: return "Féminin";
    default: return "Non renseigné";
    }
}

const char *label_purpose(int code)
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
const char *label_location(int code)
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
