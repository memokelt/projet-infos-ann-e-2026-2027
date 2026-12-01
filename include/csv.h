/*
 * csv.h — Lecture et vérification du fichier de données.
 *
 * Chaque ligne du fichier décrit UNE victime :
 *   year;collision_id;vehicle_id;location;user_type;severity;gender;birth_year;purpose
 * Le lecteur lit le fichier ligne par ligne (jamais en entier en mémoire)
 * et arrête le programme avec un message explicite à la moindre ligne invalide.
 */
#ifndef CSV_H
#define CSV_H

#include <stdint.h>
#include <stdio.h>

#define CSV_NB_FIELDS 9
#define CSV_LINE_MAX  256   /* une ligne valide fait ~35 caractères */

/* Une ligne du fichier, avec les types les plus petits possibles. */
typedef struct {
    uint32_t collision_id;
    uint16_t year;
    uint16_t vehicle_id;
    uint16_t birth_year;    /* 0 = non renseignée */
    int8_t   location;
    int8_t   user_type;
    int8_t   severity;
    int8_t   gender;
    int8_t   purpose;
} Record;

typedef struct {
    FILE         *file;
    const char   *path;
    unsigned long line_no;     /* numéro de la dernière ligne lue (pour les erreurs) */
    unsigned long nb_records;  /* nombre de lignes de données lues */
    int           pending;     /* 1 si buffer contient déjà une ligne de données */
    char          buffer[CSV_LINE_MAX];
} CsvReader;

void csv_open(CsvReader *reader, const char *path);
int  csv_next(CsvReader *reader, Record *record);
void csv_close(CsvReader *reader);

#endif
