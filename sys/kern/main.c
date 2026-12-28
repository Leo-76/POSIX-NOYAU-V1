/* Initialisation : memoire, interruptions, horloge, systeme de fichiers, premier processus */
#include "k.h"
#include "../dev/pilote.h"
#include "main/tss_pile.c"
#include "main/horloge_rtc.c"
#include "main/trap.c"
#include "main/installe.c"
#include "main/kmain.c"
