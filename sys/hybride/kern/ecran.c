/* Ecran texte VGA 80x25 (demarrage BIOS) : la meme sortie que le port serie. Repris en plus petit de
 * sys/dev/ecran.c de V1 ; l'image lineaire de l'UEFI n'est pas geree ici. */
#include "noyau.h"
#define COLS 80
#define LIGNES 25
#define VIDE 0x0720                          /* espace gris sur noir */
static volatile uint16_t *const texte = (volatile uint16_t *)0xB8000;
static int pos, etat, param;                 /* etat : 1 apres ESC, 2 dans ESC [ */

static void curseur(void)
{
    outb(0x3D4, 14); outb(0x3D5, (uint8_t)(pos >> 8));
    outb(0x3D4, 15); outb(0x3D5, (uint8_t)pos);
}
void ecran_efface(void)
{
    for (int i = 0; i < COLS * LIGNES; i++) texte[i] = VIDE;
    pos = 0;
    curseur();
}
static void defile(void)
{
    for (int i = 0; i < COLS * (LIGNES - 1); i++) texte[i] = texte[i + COLS];
    for (int i = COLS * (LIGNES - 1); i < COLS * LIGNES; i++) texte[i] = VIDE;
    pos -= COLS;
}
void ecran_car(char c)
{
    uint8_t u = (uint8_t)c;
    if (etat == 1) { etat = u == '[' ? 2 : 0; param = 0; return; }
    if (etat == 2) {                         /* seules suites comprises : ESC[H et ESC[2J */
        if (u >= '0' && u <= '9') { param = param * 10 + u - '0'; return; }
        etat = 0;
        if (u == 'H') pos = 0;
        else if (u == 'J' && param == 2) { int p = pos; ecran_efface(); pos = p; }
        curseur();
        return;
    }
    if (u == 27) { etat = 1; return; }
    if (u == '\n') pos += COLS - pos % COLS;
    else if (u == '\r') pos -= pos % COLS;
    else if (u == '\b') { if (pos) pos--; }
    else if (u == '\t') do texte[pos++] = VIDE; while (pos % 8);
    else if (u >= 32) texte[pos++] = (uint16_t)(0x0700 | u);
    while (pos >= COLS * LIGNES) defile();
    curseur();
}
