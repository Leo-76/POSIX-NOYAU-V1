/* execve : charge un executable ELF64 statique (ou un script #!) avec argv et envp */
#include "k.h"
#include "exec/execute.c"
#include "exec/sys_execve.c"
#include "exec/sys_fexecve.c"
#include "exec/exec_noyau.c"
