/* regions de l'espace d'un processus ; les pages sont fournies des l'appel.
   Les appels (mmap, munmap...) sont dans sys/bsd/kern/kern_mman.c. */
#include "k.h"
#include "mmap.h"
#include "mmap/protege_suid.c"
#include "mmap/regions.c"
#include "mmap/mmap_segment.c"
#include "mmap/mmap_detache.c"
#include "mmap/regions_copie.c"
#include "mmap/regions_libere.c"
#include "mmap/faute_page.c"
