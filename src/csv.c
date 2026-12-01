/*
 * csv.c — Lecture ligne par ligne et vérification du fichier CSV.
 */
#include "csv.h"
#include "ui.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Nom des colonnes, utilisé dans les messages d'erreur. */
static const char *FIELD_NAMES[CSV_NB_FIELDS] = {
    "year", "collision_id", "vehicle_id", "location", "user_type",
    "severity", "gender", "birth_year", "purpose"
};

/* Bornes acceptées pour chaque colonne (elles garantissent que
 * la valeur tient dans le type choisi pour Record). */
static const long FIELD_MIN[CSV_NB_FIELDS] = { 1900, 0, 0, -1, -1, -1, -1, 0, -1 };
static const long FIELD_MAX[CSV_NB_FIELDS] = { 2100, 99999999L, 65535, 127, 127, 127, 127, 2100, 127 };

/* Affichage de la progression du chargement (uniquement dans un terminal). */
#define PROGRESS_STEP 0x3FFFF   /* toutes les 262 144 lignes */

/* Lit une ligne dans reader->buffer et retire le \n / \r final.
 * Renvoie 0 en fin de fichier. */
static int read_line(CsvReader *reader)
{
    if (fgets(reader->buffer, CSV_LINE_MAX, reader->file) == NULL) {
        if (ferror(reader->file)) {
            fatal_error("lecture impossible dans le fichier '%s'", reader->path);
        }
        return 0;
    }
    reader->line_no++;

    size_t len = strlen(reader->buffer);
    if (len > 0 && reader->buffer[len - 1] != '\n' && !feof(reader->file)) {
        fatal_error("fichier '%s', ligne %lu : ligne trop longue (plus de %d caractères)",
                    reader->path, reader->line_no, CSV_LINE_MAX - 2);
    }
    while (len > 0 && (reader->buffer[len - 1] == '\n' || reader->buffer[len - 1] == '\r')) {
        reader->buffer[--len] = '\0';
    }
    return 1;
}

static int is_blank(const char *text)
{
    for (; *text != '\0'; text++) {
        if (!isspace((unsigned char)*text)) {
            return 0;
        }
    }
    return 1;
}

/*
 * Lit la colonne n°index à partir de *cursor, vérifie qu'il s'agit
 * d'un entier dans les bornes, puis avance *cursor après le ';'.
 */
static long parse_field(CsvReader *reader, char **cursor, int index)
{
    char *start = *cursor;
    char *end;

    errno = 0;
    long value = strtol(start, &end, 10);
    if (end == start) {
        fatal_error("fichier '%s', ligne %lu : colonne %d (%s) vide ou non numérique",
                    reader->path, reader->line_no, index + 1, FIELD_NAMES[index]);
    }
    while (*end == ' ' || *end == '\t') {
        end++;
    }
    if (errno == ERANGE || value < FIELD_MIN[index] || value > FIELD_MAX[index]) {
        fatal_error("fichier '%s', ligne %lu : valeur de %s hors limites [%ld ; %ld]",
                    reader->path, reader->line_no, FIELD_NAMES[index],
                    FIELD_MIN[index], FIELD_MAX[index]);
    }

    if (index == CSV_NB_FIELDS - 1) {            /* dernière colonne */
        if (*end != '\0') {
            fatal_error("fichier '%s', ligne %lu : contenu inattendu après la colonne %s "
                        "(%d colonnes attendues)",
                        reader->path, reader->line_no, FIELD_NAMES[index], CSV_NB_FIELDS);
        }
    } else if (*end != ';') {
        if (*end == '\0') {
            fatal_error("fichier '%s', ligne %lu : seulement %d colonne(s) au lieu de %d",
                        reader->path, reader->line_no, index + 1, CSV_NB_FIELDS);
        }
        fatal_error("fichier '%s', ligne %lu : caractère inattendu '%c' dans la colonne %s",
                    reader->path, reader->line_no, *end, FIELD_NAMES[index]);
    } else {
        end++;                                   /* on saute le ';' */
    }
    *cursor = end;
    return value;
}

/* Ouvre le fichier et saute l'éventuelle ligne d'en-tête. */
void csv_open(CsvReader *reader, const char *path)
{
    reader->path = path;
    reader->line_no = 0;
    reader->nb_records = 0;
    reader->pending = 0;
    reader->file = fopen(path, "r");
    if (reader->file == NULL) {
        fatal_error("impossible d'ouvrir le fichier '%s' (%s)", path, strerror(errno));
    }

    /* Première ligne non vide : en-tête ou déjà une donnée ? */
    while (read_line(reader)) {
        if (is_blank(reader->buffer)) {
            continue;
        }
        char *p = reader->buffer;
        while (isspace((unsigned char)*p)) {
            p++;
        }
        if (isdigit((unsigned char)*p) || *p == '-') {
            reader->pending = 1;                 /* pas d'en-tête */
        } else {
            int separators = 0;                  /* en-tête : on vérifie juste le format */
            for (; *p != '\0'; p++) {
                separators += (*p == ';');
            }
            if (separators != CSV_NB_FIELDS - 1) {
                fatal_error("fichier '%s' : en-tête invalide (%d colonnes séparées par ';' attendues)",
                            path, CSV_NB_FIELDS);
            }
        }
        return;
    }
    fatal_error("le fichier '%s' est vide", path);
}

/* Lit la prochaine ligne de données dans *record.
 * Renvoie 1 si une ligne a été lue, 0 en fin de fichier. */
int csv_next(CsvReader *reader, Record *record)
{
    for (;;) {
        if (reader->pending) {
            reader->pending = 0;
        } else if (!read_line(reader)) {
            if (ui_color) {
                fprintf(stderr, "\r\033[K");     /* efface la ligne de progression */
            }
            return 0;
        }
        if (!is_blank(reader->buffer)) {
            break;                               /* on ignore les lignes vides */
        }
    }

    char *cursor = reader->buffer;
    record->year         = (uint16_t)parse_field(reader, &cursor, 0);
    record->collision_id = (uint32_t)parse_field(reader, &cursor, 1);
    record->vehicle_id   = (uint16_t)parse_field(reader, &cursor, 2);
    record->location     = (int8_t)parse_field(reader, &cursor, 3);
    record->user_type    = (int8_t)parse_field(reader, &cursor, 4);
    record->severity     = (int8_t)parse_field(reader, &cursor, 5);
    record->gender       = (int8_t)parse_field(reader, &cursor, 6);
    record->birth_year   = (uint16_t)parse_field(reader, &cursor, 7);
    record->purpose      = (int8_t)parse_field(reader, &cursor, 8);

    reader->nb_records++;
    if (ui_color && (reader->nb_records & PROGRESS_STEP) == 0) {
        char buf[UI_NUM_BUF];
        fprintf(stderr, "\r  Chargement… %s lignes lues", ui_num(reader->nb_records, buf));
    }
    return 1;
}

/* Ferme le fichier ; arrête le programme s'il ne contenait aucune donnée. */
void csv_close(CsvReader *reader)
{
    fclose(reader->file);
    reader->file = NULL;
    if (reader->nb_records == 0) {
        fatal_error("le fichier '%s' ne contient aucune ligne de données", reader->path);
    }
}
