/* Systeme de fichiers persistant, monte sur /disque.
   Blocs de 4 Ko : superbloc, carte des blocs libres, table des inodes, donnees. Chaque inode a un
   bloc d'indirection (512 numeros), soit 2 Mo par fichier. Les inodes du disque occupent les
   cases NRAM a NINODE-1 de la table en memoire : les repertoires gardent ainsi les memes numeros
   d'un demarrage a l'autre. Ecriture immediate, sans journal : une coupure peut laisser le disque
   incoherent. Seul un disque vierge (premier bloc nul) est formate. */
#include "k.h"
#include "disque/disque_inode.c"
#include "disque/disque_present.c"
#include "disque/disque_lit.c"
#include "disque/disque_ecrit.c"
#include "disque/disque_tronque.c"
#include "disque/disque_sync.c"
#include "disque/disque_monte.c"
#include "disque/disque_etat.c"
