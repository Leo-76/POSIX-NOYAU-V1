/* Trace des appels systeme d'un processus et de ses fils, ecrite dans un fichier ouvert par le
   processus lui-meme. Une ligne : "pid numero a b c resultat [chemin]", en hexadecimal sauf pid et numero.
   Une execution qui change d'identite (set-uid, set-gid) arrete la trace. */
#include "k.h"
#include "trace/sys_trace.c"
#include "trace/trace_prend.c"
#include "trace/trace_ecrit.c"
