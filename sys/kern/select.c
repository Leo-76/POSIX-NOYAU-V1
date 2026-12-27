/* select, pselect et poll : on reexamine les descripteurs a chaque tic */
#include "k.h"
#include "select/sys_select.c"
#include "select/sys_poll.c"
#include "select/sys_ppoll.c"
