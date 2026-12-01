/*
 * crash_list.c — Gestion des listes de véhicules et de victimes.
 */
#include "crash_list.h"
#include "ui.h"

#include <stdlib.h>

/*
 * Renvoie le véhicule d'identifiant id, en le créant s'il n'existe pas.
 * La liste est gardée triée par identifiant croissant (affichage ordonné,
 * même si le fichier est mélangé).
 *
 * Le type de trajet est en pratique renseigné sur la ligne du conducteur
 * et vaut souvent 0 (non renseigné) pour les passagers : on garde donc
 * la première valeur renseignée (> 0) rencontrée pour ce véhicule.
 */
Vehicle *vehicle_get_or_add(Vehicle **head, uint16_t id, int8_t purpose)
{
    Vehicle **link = head;

    while (*link != NULL && (*link)->id < id) {
        link = &(*link)->next;
    }
    if (*link != NULL && (*link)->id == id) {
        Vehicle *existing = *link;
        if (existing->purpose <= 0 && purpose > 0) {
            existing->purpose = purpose;
        }
        return existing;
    }

    Vehicle *vehicle = xcalloc(1, sizeof *vehicle);
    vehicle->id = id;
    vehicle->purpose = purpose;
    vehicle->next = *link;
    *link = vehicle;
    return vehicle;
}

/* Ajoute une copie de *data à la FIN de la liste des victimes du véhicule
 * (on conserve l'ordre du fichier). */
void victim_append(Vehicle *vehicle, const Victim *data)
{
    Victim *victim = xcalloc(1, sizeof *victim);
    *victim = *data;
    victim->next = NULL;

    Victim **link = &vehicle->victims;
    while (*link != NULL) {
        link = &(*link)->next;
    }
    *link = victim;
}

/* Libère tous les véhicules de la liste ainsi que leurs victimes. */
void vehicle_list_free(Vehicle *head)
{
    while (head != NULL) {
        Vehicle *next_vehicle = head->next;
        Victim *victim = head->victims;
        while (victim != NULL) {
            Victim *next_victim = victim->next;
            free(victim);
            victim = next_victim;
        }
        free(head);
        head = next_vehicle;
    }
}
