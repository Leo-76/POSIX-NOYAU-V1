/* libcalendar (-l calendar) : calculs sur les dates du calendrier gregorien, a partir de l'an 1.
   Interface propre a ce systeme. */
#ifndef CALENDAR_H
#define CALENDAR_H

int cal_bissextile(int an);
int cal_longueur(int an, int mois);                     /* jours du mois, mois de 1 a 12 */
long cal_jour(int an, int mois, int jour);              /* numero de jour ; 1er janvier de l'an 1 : 0 */
void cal_date(long numero, int *an, int *mois, int *jour);
int cal_semaine(long numero);                           /* 0 = lundi */
int cal_semaine_iso(long numero);                       /* numero de semaine ISO 8601 */
long cal_paques(int an);                                /* numero du dimanche de Paques */
#endif
