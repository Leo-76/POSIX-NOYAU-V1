/* Le « noyau » : chargement des programmes a.out de V7, appels système traduits
   vers la machine hôte, signaux.  Usage : pdp11 [-t] racine /bin/sh [arguments]  */
#include "pdp11.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/times.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <utime.h>
#include "systeme/charge.c"
#include "systeme/appel_systeme.c"
#include "systeme/main.c"
