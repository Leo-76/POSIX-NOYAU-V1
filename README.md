# POSIX-NOYAU-libre

Petit noyau x86_64 pédagogique, écrit en C, qui offre à ses programmes les appels POSIX de base :
processus, fils d'exécution, mémoire partagée, fichiers, tubes, signaux, terminal. Il démarre sous QEMU jusqu'à un shell.

**Ce n'est pas un système conforme à POSIX.** Il n'a été passé à aucune suite officielle (VSX, PCTS)
et la conformité reste très partielle.

![Menu de démarrage](docs/osp-menu.png)

![Le shell OSP, clavier AZERTY](docs/osp-shell.png)

Mesure avec posixtestsuite : [tests/pts/RESULTATS.md](tests/pts/RESULTATS.md).

## Construire et lancer

Il faut `x86_64-elf-gcc` et `qemu-system-x86_64` (sous Linux x86_64 : `make CROSS=`).

```bash
make            # build/noyau.elf
make run        # console dans le terminal (quitter : commande arret, ou Ctrl-A puis X)
make test       # essais automatiques sous QEMU
make iso        # build/posix-noyau.iso (grub-mkrescue, ou Docker s'il manque)
python3 tests/essais.py --iso build/posix-noyau.iso
python3 tests/clavier.py    # ISO + clavier PS/2 + captures d'écran
make run-disque             # comme make run, avec un disque persistant (build/disque.img)
```

## Le shell

Aucun émulateur ni code de shell repris : `user/bin/sh.c` s'exécute directement sur le noyau.

- `if`, `while`, `until`, `for`, `case`, `{ }`, `( )`, fonctions, `local`, `return`, `break`, `continue`
- `$(...)`, `$((...))`, `${v:-m}` `${v%m}` `${v##m}` `${#v}`, `"$@"`, documents en ligne
- `test` / `[`, `read`, `printf`, `trap`, `shift`, `eval`, `.`, `getopts`, `alias`, `times`, `set -e -u -x -f -C -a -n -o`
- flèches, historique, recherche Ctrl-R, complétion par Tab, Ctrl-A E U K C D
- utilitaires (options usuelles seulement) : `sort`, `uniq`, `cut`, `tr`, `head`, `tail`, `nl`, `grep`, `sed`, `expr`,
  `find`, `xargs`, `cmp`, `od`, `date`, `du`, `tee`, `seq`, `basename`, `dirname`, `which`, `sync`, `chown`

## Essais

| Essai | Contenu | Résultat au 25/12/2026 |
|---|---|---|
| `essais` (dans le noyau) | 72 essais : processus, fichiers, tubes, signaux, mémoire, fils, sémaphores, messages, aio | 72/72 |
| `tests/shell.py` | 77 essais du shell et des utilitaires, 12 de l'édition de ligne | 89/89 (`-kernel`) |
| `tests/essais.py` | les 72, plus 24 contrôles du terminal, des travaux et du shell | 96/96 (`-kernel` et ISO) |
| `tests/disque.py` | écriture, redémarrage, relecture ; disque inconnu laissé intact | 6/6 (`-kernel` et ISO) |
| `tests/clavier.py` | démarrage de l'ISO et saisie au clavier AZERTY | 3/3 |
| `tests/sans_serie.py` | démarrage sans port série (cas de Parallels) | 1/1 |

Testé sous QEMU en émulation sur macOS uniquement. **Ni matériel réel, ni Parallels, ni VirtualBox.**

## Ce qui est fait

- **Processus** : pagination et mémoire isolée par processus, programmes ELF64 en anneau 3,
  `fork`, `execve` (argv, envp, scripts `#!`, set-uid), `posix_spawn` (`spawn.h`, écrit avec `fork`), `_exit`, `waitpid` (`WNOHANG`, `WUNTRACED`),
  orphelins adoptés par init, groupes et sessions, `brk`, `alarm`, `nanosleep`, `times`.
- **Mémoire** : `mmap` (anonyme ou fichier, privé ou partagé, `MAP_FIXED`), `munmap`, `mprotect`, `msync`,
  `mlock`, `shm_open` ; `SIGSEGV` et `SIGBUS`. Les pages sont fournies dès l'appel (pas de pagination à la demande).
- **Fils d'exécution** : `pthread.h` (création, `join`, mutex, variables de condition, verrous lecteurs-rédacteur,
  barrières, données par fil, annulation, `pthread_kill`), écrit sur un appel de création de fil et un `futex`.
- **IPC et asynchrone** : sémaphores anonymes et nommés, files de messages (`mq_notify` compris), `aio` et
  `lio_listio` (un fil de travail par processus).
- **Signaux** : `sigaction` (`sa_mask`, `SA_RESTART`, `SA_NODEFER`, `SA_RESETHAND`, `SA_NOCLDSTOP`,
  `SA_NOCLDWAIT`), `sigprocmask`, `sigpending`, `sigsuspend`, `pause`, `kill` avec contrôle des droits,
  arrêt et reprise, `EINTR`, fautes du processeur traduites en signaux.
- **Fichiers** : arborescence en mémoire, `open`, `read`, `write`, `lseek`, `ftruncate`, `stat`, `fstat`,
  `access`, `link`, `unlink`, `rename`, `mkdir`, `rmdir`, lecture de répertoire, `chdir`, `getcwd`,
  droits, `chmod`, `fchmod`, propriétaires, `umask`, bit collant, `utime`, `dup`, `dup2`, `fcntl`.
- **Disque** : pilote IDE (mode programmé, disque maître du premier canal) et système de fichiers maison
  monté sur `/disque`, écrit immédiatement. Un disque vierge (premier bloc nul) est formaté ; tout autre
  contenu est laissé intact. 256 fichiers et dossiers, 2 Mo par fichier. Pas de journal : une coupure en
  cours d'écriture peut laisser le système de fichiers incohérent. Sans disque, le démarrage est inchangé.
- **Tubes** : `pipe` et FIFO, écritures atomiques jusqu'à `PIPE_BUF`, `SIGPIPE`, `O_NONBLOCK`.
- **Terminal** : série, écran VGA et clavier PS/2 ; mode canonique ou brut (`termios` réduit),
  Ctrl-C, Ctrl-\\, Ctrl-Z, Ctrl-D, `SIGTTIN`, `SIGTTOU`, `SIGHUP`.
- **Utilisateur** : mini libc, init, shell écrit de zéro (tubes, redirections, structures, fonctions, `$(...)`,
  `jobs` `fg` `bg`), utilitaires réunis dans `boite`.

Essayé aussi dans Parallels (Intel, BIOS, sans port série) : démarrage et 59/59 essais.

## Ajouts récents

- Noyau : verrous d'enregistrement `fcntl` (avec `EDEADLK`), groupes supplémentaires, groupes de
  processus orphelins, `termios` (`VMIN`/`VTIME`, `tcflush`, `tcflow`, modes d'entrée).
- Libc : `FILE *` et `scanf`, `setjmp`/`sigsetjmp`, temps (`gmtime`, `mktime`, `strftime`, `TZ` sans heure
  d'été), `/etc/passwd` et `/etc/group`, `sysconf`/`pathconf`, `qsort`, `strtok`, `system`, locale `C`.

## Ce qui manque

- **Disque** : seul `/disque` persiste ; IDE seulement (ni AHCI ni virtio), pas de partitions, de journal
  ni de vérificateur.
- Threads : pas d'héritage de priorité, pas de mutex robustes. Sémaphores et files System V absents.
- `poll`, liens symboliques, réseau.
- **Calcul flottant** : SSE et x87 ne sont pas activés ; un programme qui les utilise reçoit `SIGILL`.
- `termios` : un seul terminal ; vitesses et format des caractères mémorisés mais sans effet.
- Libc : partielle. Pas de flottants (donc ni `<math.h>`, ni `%f`, ni `difftime`), de caractères larges,
  de catalogues de messages, de `glob`, de `popen` ; seule la locale `C` existe.
- Shell : proche d'un `sh` POSIX mais non certifié (pas de `fc`, `ulimit`, `hash`). Manquent aussi `awk`,
  `ed`, `make`, `vi`, `ps`.
- Noyau : un seul processeur, non préemptible, pas de copie à l'écriture, pas de SMEP/SMAP,
  démarrage BIOS seulement (pas d'UEFI).

Limites fixes : 64 processus, 128 fils d'exécution, 128 projections par processus, 32 descripteurs par processus, 512 inodes en mémoire et 256 sur disque, 2 Mo par fichier,
noms de 59 caractères, 16 Ko d'arguments, pile utilisateur de 128 Ko.

## Organisation

    include/abi.h   interface partagée (numéros d'appels et de signaux de Linux x86_64, structures)
    kernel/         démarrage, mémoire, processus, signaux, fichiers, terminal, exec, appels
    user/           crt0, libc, programmes (dont essais.c)
    tests/  iso/    pilotes QEMU, fabrication de l'ISO

Les appels passent par `int 0x80` avec les registres 64 bits ; des binaires Linux ne tournent pas
pour autant sur ce noyau.

## Origine

Code écrit pour ce projet, avec l'aide d'un assistant IA (Claude). Une première version a été écrite d'après la
connaissance générale de POSIX, puis complétée en consultant un guide sur POSIX, qui n'est pas distribué ici.

## Licence

MIT, voir [LICENSE](LICENSE). Les suites de tests citées (posixtestsuite, etc.) ne sont pas incluses et gardent
leurs propres licences. POSIX est une marque de l'IEEE.
