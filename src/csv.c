/*
 * csv.c — Lecture ligne par ligne et vérification du fichier CSV.
 *
 * Chaque ligne est découpée avec sscanf, qui renvoie le nombre de valeurs
 * qu'il a réussi à lire : s'il n'y en a pas exactement 9, la ligne est invalide.
 */
#include "csv.h"
#include "ui.h"

#include <stdlib.h>
#include <string.h>

/* Lit une ligne dans reader->buffer et enlève le \n (et le \r de Windows).
 * Renvoie 0 à la fin du fichier, 1 sinon. */
static int lireLigne(CsvReader *reader)
{
    if (fgets(reader->buffer, CSV_LINE_MAX, reader->file) == NULL) {
        return 0;                                   // fin du fichier
    }
    reader->line_no++;

    int len = strlen(reader->buffer);
    if (len > 0 && reader->buffer[len - 1] != '\n' && !feof(reader->file)) {
        fatal_error("fichier '%s', ligne %lu : ligne trop longue",
                    reader->path, reader->line_no);
    }
    while (len > 0 && (reader->buffer[len - 1] == '\n' || reader->buffer[len - 1] == '\r')) {
        len--;
        reader->buffer[len] = '\0';
    }
    return 1;
}

/* Ouvre le fichier et saute la ligne d'en-tête si elle existe. */
void csv_open(CsvReader *reader, const char *path)
{
    reader->path = path;
    reader->line_no = 0;
    reader->nb_records = 0;
    reader->pending = 0;

    reader->file = fopen(path, "r");
    if (reader->file == NULL) {
        fatal_error("impossible d'ouvrir le fichier '%s'", path);
    }

    if (!lireLigne(reader)) {
        fatal_error("le fichier '%s' est vide", path);
    }
    /* Si la 1re ligne commence par un chiffre, c'est déjà une donnée :
     * on la garde pour le prochain appel à csv_next. Sinon c'est l'en-tête. */
    if (reader->buffer[0] >= '0' && reader->buffer[0] <= '9') {
        reader->pending = 1;
    }
}

/* Lit la prochaine ligne de données dans *record.
 * Renvoie 1 si une ligne a été lue, 0 à la fin du fichier. */
int csv_next(CsvReader *reader, Record *record)
{
    int annee, id, vehicule, place, type, gravite, genre, naissance, trajet;
    char reste;

    /* On récupère une ligne non vide */
    do {
        if (reader->pending) {
            reader->pending = 0;                    // ligne déjà lue par csv_open
        } else if (!lireLigne(reader)) {
            return 0;                               // fin du fichier
        }
    } while (reader->buffer[0] == '\0');            // on saute les lignes vides

    /* sscanf renvoie le nombre de valeurs lues :
     * moins de 9 = colonne manquante ou non numérique, 10 = caractères en trop */
    int n = sscanf(reader->buffer, "%d;%d;%d;%d;%d;%d;%d;%d;%d%c",
                   &annee, &id, &vehicule, &place, &type,
                   &gravite, &genre, &naissance, &trajet, &reste);
    if (n != 9) {
        fatal_error("fichier '%s', ligne %lu : ligne invalide "
                    "(9 nombres séparés par ';' attendus)", reader->path, reader->line_no);
    }

    /* Vérification des valeurs */
    if (annee < 1900 || annee > 2100) {
        fatal_error("fichier '%s', ligne %lu : année invalide (%d)",
                    reader->path, reader->line_no, annee);
    }
    if (id < 0 || id > 99999999) {
        fatal_error("fichier '%s', ligne %lu : numéro d'accident invalide (%d)",
                    reader->path, reader->line_no, id);
    }
    if (vehicule < 0 || vehicule > 65535 || naissance < 0 || naissance > 2100) {
        fatal_error("fichier '%s', ligne %lu : véhicule ou année de naissance invalide",
                    reader->path, reader->line_no);
    }
    if (place < -1 || place > 127 || type < -1 || type > 127 || gravite < -1 || gravite > 127
        || genre < -1 || genre > 127 || trajet < -1 || trajet > 127) {
        fatal_error("fichier '%s', ligne %lu : code hors limites",
                    reader->path, reader->line_no);
    }

    /* On range les valeurs dans la structure */
    record->year = annee;
    record->collision_id = id;
    record->vehicle_id = vehicule;
    record->location = place;
    record->user_type = type;
    record->severity = gravite;
    record->gender = genre;
    record->birth_year = naissance;
    record->purpose = trajet;

    reader->nb_records++;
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
