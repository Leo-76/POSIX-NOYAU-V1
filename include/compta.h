/* Comptabilite des processus et etat de la machine, partages entre le noyau et les programmes */
#ifndef COMPTA_H
#define COMPTA_H

#define COMPTA_SESSION 1                /* le processus menait une session */
#define COMPTA_SIGNAL 2                 /* tue par un signal */

struct compta {                         /* un enregistrement par processus termine */
    char nom[16];
    unsigned uid, drapeaux;
    long debut;                         /* date, en secondes */
    unsigned long duree, utime, stime;  /* en tics */
};
struct etat_machine {
    unsigned long tics, utilisateur, noyau, repos;
    unsigned long lus, ecrits;          /* secteurs du disque IDE */
    unsigned long processus, processus_max, fils, fils_max, fichiers, fichiers_max, inodes, inodes_max,
                  prises, prises_max, pages_libres, pages;
};
#endif
