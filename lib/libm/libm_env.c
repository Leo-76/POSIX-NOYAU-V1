/* environnement flottant : les indicateurs et l'arrondi de x87 (long double) et de SSE (float, double) */
#include <fenv.h>
#include "env/fetestexcept.c"
#include "env/feclearexcept.c"
#include "env/feraiseexcept.c"
#include "env/fegetexceptflag.c"
#include "env/fesetexceptflag.c"
#include "env/fegetround.c"
#include "env/fesetround.c"
#include "env/fegetenv.c"
#include "env/fesetenv.c"
#include "env/feholdexcept.c"
#include "env/feupdateenv.c"
