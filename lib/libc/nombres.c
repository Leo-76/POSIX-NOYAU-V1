/* conversions entre nombres a virgule et texte, exactes : arithmetique sur de grands entiers.
   Tout long double fini vaut m * 2^e, donc a un developpement decimal fini. */
#include <libc.h>
#include <wchar.h>
#include <posix.h>
#include <loc_bin.h>
#include "nombres/__formate_flottant.c"
#include "nombres/arrondi_fraction.c"
#include "nombres/lis.c"
#include "nombres/strtof.c"
#include "nombres/strtod.c"
#include "nombres/strtold.c"
#include "nombres/atof.c"
#include "nombres/difftime.c"
#include "nombres/wcstof.c"
#include "nombres/wcstod.c"
#include "nombres/wcstold.c"
#include "nombres/fma_exact.c"
#include "nombres/fmaf.c"
#include "nombres/fma.c"
#include "nombres/fmal.c"
