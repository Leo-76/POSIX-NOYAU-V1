/* c17 : compilateur d'un sous-ensemble du C, ecrit pour ce systeme */
#include <libc.h>
#include <posix.h>
#include <fcntl.h>
#include "../elf64.h"
#include "c17_pp.h"
#include "assemble.h"
#include "c17_cc.h"
#include "c17_gen.h"
#include "c17_ld.h"
#include "pilote/tire_archive.c"
#include "pilote/main.c"
