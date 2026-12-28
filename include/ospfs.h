/* Le format du systeme de fichiers de /disque (sys/fs/disque.c), pour les outils qui le lisent.
   Blocs de 4 Ko : superbloc, carte des blocs occupes, table des inodes, donnees. */
#ifndef OSPFS_H
#define OSPFS_H
#include "libc.h"

#define OSPFS_BLOC 4096
#define OSPFS_MAGIE "OSPFS01"
#define OSPFS_BASE 512                  /* numero du premier inode du disque, moins un */
#define OSPFS_INODES 256
#define OSPFS_CARTE 1                   /* premier bloc de la carte */
#define OSPFS_NB_CARTE 2
#define OSPFS_TABLE (OSPFS_CARTE + OSPFS_NB_CARTE)
#define OSPFS_NB_TABLE 4
#define OSPFS_DONNEES (OSPFS_TABLE + OSPFS_NB_TABLE)
#define OSPFS_PAR_FICHIER 512           /* blocs d'un fichier, par un bloc d'indirection */

struct ospfs_super { char magie[8]; unsigned blocs, base; };
struct ospfs_inode { unsigned mode, uid, gid, nlink, rdev, indirect; unsigned long size; long atime, mtime, ctime; unsigned reserve[2]; };
struct ospfs_entree { unsigned ino; char nom[60]; };          /* ino 0 : case libre */
#endif
