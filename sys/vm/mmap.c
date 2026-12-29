/* mmap, munmap, mprotect, msync, mlock : regions de l'espace d'un processus.
   Les pages sont fournies des l'appel. MAP_SHARED sur un fichier projette les pages memes du
   fichier (il vit en memoire) : read, write et les projections voient la meme chose. */
#include "k.h"
#include "mmap/protege_suid.c"
#include "mmap/sys_mmap.c"
#include "mmap/mmap_segment.c"
#include "mmap/mmap_detache.c"
#include "mmap/sys_munmap.c"
#include "mmap/sys_mprotect.c"
#include "mmap/sys_msync.c"
#include "mmap/sys_mlock.c"
#include "mmap/regions_copie.c"
#include "mmap/regions_libere.c"
#include "mmap/faute_page.c"
