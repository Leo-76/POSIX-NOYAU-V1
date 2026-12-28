/* Aiguillage des appels systeme : int 0x80, numero dans rax, arguments rdi rsi rdx r10 */
#include "k.h"
#include "compta.h"
#include "../dev/pilote.h"
#include "syscall/changes_de_temps.c"
#include "syscall/appel_at_corps.c"
#include "syscall/appel.c"
#include "syscall/syscall.c"
