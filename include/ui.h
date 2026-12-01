/*
 * ui.h — Fonctions utilitaires communes à tous les modes :
 *   - gestion des erreurs fatales et des allocations sécurisées ;
 *   - saisie robuste d'entiers au clavier ;
 *   - affichage (couleurs ANSI, titres, barres, nombres formatés) ;
 *   - libellés lisibles des codes du fichier CSV.
 */
#ifndef UI_H
#define UI_H

#include <stddef.h>

/* ---- Couleurs ANSI (désactivées si la sortie n'est pas un terminal) ---- */
extern int ui_color;                       /* 1 si les couleurs sont actives */
#define COL(code) (ui_color ? (code) : "")
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define DIM     "\033[2m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"

/* Taille minimale du tampon à fournir à ui_num() */
#define UI_NUM_BUF 32

/* ---- Initialisation / erreurs / mémoire ---- */
void  ui_init(void);
void  fatal_error(const char *format, ...);
void *xcalloc(size_t count, size_t size);

/* ---- Saisie ---- */
int ui_read_long(const char *prompt, long min, long max, long *out);

/* ---- Affichage ---- */
void        ui_title(const char *title);
void        ui_separator(int width);
void        ui_pad(const char *text, int width);
void        ui_pad_left(const char *text, int width);
void        ui_repeat(const char *glyph, int count);
const char *ui_num(unsigned long value, char *buffer);
double      ui_percent(unsigned long part, unsigned long total);

/* ---- Libellés des codes du fichier ---- */
const char *label_severity(int code);
const char *label_user_type(int code);
const char *label_gender(int code);
const char *label_purpose(int code);
const char *label_location(int code);

#endif
