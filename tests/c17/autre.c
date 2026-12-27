#include "autre.h"
int autre_globale = 9;
static int carre(int x) { return x * x; }
int autre_fonction(int x) { return carre(x); }
const char *autre_nom(void) { return "autre"; }
