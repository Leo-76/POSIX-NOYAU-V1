/* issetugid, a la maniere de BSD : le programme doit-il se mefier de son
   environnement ? Vrai apres l'execution d'un fichier set-uid ou set-gid, ou
   apres un changement d'identite sans nouvel execve. */
#include "k.h"

long sys_issetugid(void) { return cur->sugid; }
