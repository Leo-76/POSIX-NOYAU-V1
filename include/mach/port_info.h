/* inventaire des ports et des semaphores (pour lsmp) ; propre a ce systeme */
#ifndef MACH_PORT_INFO_H
#define MACH_PORT_INFO_H
#include "semaphore.h"

#define OBJET_PORT 1
#define OBJET_SEMAPHORE 2
struct mach_objet {
    int genre, pid;
    unsigned int uid, nom;
    int valeur;                         /* messages en file, ou valeur du semaphore */
    int attentes;                       /* fils qui attendent (semaphore) */
    char inscrit[BOOTSTRAP_NAME_MAX];   /* nom dans l'annuaire, ou vide */
};
/* *index part de 0 ; KERN_INVALID_ARGUMENT quand il n'y a plus rien.
   On ne voit que les objets de son utilisateur (tous pour root). */
kern_return_t mach_port_space_next(int *index, struct mach_objet *objet);
#endif
