# POSIX-NOYAU

Noyau x86_64 pédagogique, écrit en C, qui offre à ses programmes les appels POSIX de base :
processus, fils d'exécution, mémoire partagée, fichiers, tubes, signaux, terminal. Il démarre sous QEMU jusqu'à un shell.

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

Aucun émulateur ni code de shell repris : `bin/sh/sh.c` s'exécute directement sur le noyau.

- `if`, `while`, `until`, `for`, `case`, `{ }`, `( )`, fonctions, `local`, `return`, `break`, `continue`
- `$(...)`, `$((...))`, `${v:-m}` `${v%m}` `${v##m}` `${#v}`, `"$@"`, documents en ligne
- `ulimit -f`, `hash`, `fc`
- `test` / `[`, `read`, `printf`, `trap`, `shift`, `eval`, `.`, `getopts`, `alias`, `times`, `set -e -u -x -f -C -a -n -o`
- flèches, historique, recherche Ctrl-R, complétion par Tab, Ctrl-A E U K C D
- utilitaires (options usuelles seulement) : `sort`, `uniq`, `cut`, `tr`, `head`, `tail`, `nl`, `grep`, `sed`, `expr`,
  `find`, `xargs`, `cmp`, `od`, `date`, `du`, `tee`, `seq`, `basename`, `dirname`, `which`, `sync`, `chown`,
  `chgrp`, `comm`, `join`, `paste`, `split`, `tty`, `cksum`, `dd`, `diff` (format normal seulement), `ps` ; `ls`, `cp`, `rm` et `mv` avec les options de POSIX les plus courantes, `fold`, `cal`, `logname`, `nohup`, `more`, `stty`,
  `file`, `pathchk`, `getconf`, `time`, `uuencode`, `uudecode`, `strings`, `tsort`, `expand`, `unexpand`, `asa`, `logger`, `locale`, `mesg`, `kill`, `printf`, `pr`,
  `ed`, `bc`, `pax` (archives ustar), `link`, `unlink`, `what`, `csplit`, `compress`, `uncompress`, `zcat`,
  `id`, `df`, `nice`, `renice`, `fuser`, `newgrp`, `at`, `batch`, `crontab`
- `vi`, `view` et `ex` (écrits pour ce système) ; `tput`, `tabs`, `tic`, `infocmp`, `untic`
- nouveautés de POSIX.1-2024 : `readlink`, `realpath`, `timeout`, `gettext`, `ngettext`, `msgfmt`, `xgettext` ;
  `ln -s`, `mkdir -p -m`.

## Essais

| Essai | Contenu | Résultat au 26/12/2026 |
|---|---|---|
| `essais` (dans le noyau) | 74 essais : processus, fichiers, tubes, signaux, mémoire, fils, sémaphores, messages, aio | 74/74 |
| `tests/shell.py` | 391 essais du shell (dont les programmes `essai_if`, 65 contrôles, et `essai_fp`, 61 contrôles sur les nombres à virgule et l'horloge du processeur, et `essai_vi`, 146 contrôles sur `vi`, `ex`, terminfo et curses, et `essai_reseau`, 101 contrôles sur les prises, et `essai_base`, 41 contrôles sur `getopt`, `popen`, chaînes, nombres, dates et comptes, et `essai_c17`, 22 contrôles du compilateur, et `essai_devt`, 33 contrôles des outils de développement, et `essai_plus`, 33 contrôles, et `essai_noyau`, 83 contrôles du noyau, puis `ipcs` et `ipcrm`) et des utilitaires, 12 de l'édition de ligne | 403/403 (`-kernel` et ISO) |
| `tests/essais.py` | les 74, plus 24 contrôles du terminal, des travaux et du shell | 98/98 (`-kernel` et ISO) |
| `tests/securite.py` | `passwd`, `su`, `login` et `chiffre` sans `RDRAND` (aléa de repli) et avec (`--max`) | 28/28 et 25/25 (`-kernel` et ISO) |
| `tests/systeme.py` | `fc`, `crontab` et exécution par `cron` | 19/19 (`-kernel` et ISO) |
| `tests/disque.py` | écriture, redémarrage, relecture ; disque inconnu laissé intact | 7/7 (`-kernel` et ISO) |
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
- **Nombres à virgule** : `float` et `double` (SSE2), `long double` (x87) ; chaque fil a ses registres et son mode
  d'arrondi, repris par `fork`, remis à neuf par `exec` et dans un gestionnaire de signal. `math.h`, `fenv.h`,
  `complex.h`, `tgmath.h`, `float.h`, `%a %e %f %g` et `strtod` (conversions exactes), `difftime`.
  Les fonctions transcendantes sont approchées : l'erreur n'est bornée par aucune preuve.
- **Écran** : la console comprend les principales séquences VT100/ANSI ; taille du terminal (`tcgetwinsize`,
  `SIGWINCH`), `term.h` (terminfo, dans un format compilé propre à ce système) et `curses.h` pour les caractères simples (fenêtres, tampons, couleurs, étiquettes de touches).
- **Prises** : `AF_UNIX` (flots, datagrammes, `SOCK_SEQPACKET`, descripteurs passés par `SCM_RIGHTS`) et
  boucle locale IPv4 (flots et datagrammes), sans carte réseau ; `getaddrinfo`, `getnameinfo`, `inet_pton` et
  `inet_ntop`, bases `/etc/hosts`, `services`, `protocols`, `networks`.
- **Compilateur** : `c17`, écrit pour ce système, compile un sous-ensemble du C en code x86_64 et fait lui-même
  l'édition des liens avec la bibliothèque (en-têtes dans `/usr/include`). Il lit les types entiers, pointeurs,
  tableaux, structures (aussi par valeur), unions, énumérations, littéraux composés et larges, `va_list`, le
  préprocesseur et plusieurs fichiers (`-c`, `-E`, `-o`, `-D`, `-U`, `-I`, `-l`). Il ne compile ni les nombres à
  virgule, ni `_Complex`, `_Atomic`, `_Thread_local`, les champs de bits, les tableaux de taille variable,
  `_Generic`, les définitions de fonctions à l'ancienne, l'assembleur en ligne ou les extensions GNU ; il
  s'arrête alors avec un message. Il n'optimise pas. Il lit les archives `.a` (`-l`, `-L`) et se compile lui-même.
- **Outils de développement** : `make`, `lex`, `yacc`, `awk`, `m4`, `patch`, `ar`, `nm`, `strip`, `cflow`,
  `ctags`, `cxref`, avec `-l l` et `-l y`. `make` lance ses commandes une par une. `cflow`, `ctags` et `cxref`
  n'exécutent pas le préprocesseur. `lex` et `yacc` produisent du C que `c17` compile. Le programme `essai_devt`
  les essaie.
- **Signaux** : `sigaction` (`sa_mask`, `SA_RESTART`, `SA_NODEFER`, `SA_RESETHAND`, `SA_NOCLDSTOP`,
  `SA_NOCLDWAIT`), `sigprocmask`, `sigpending`, `sigsuspend`, `pause`, `kill` avec contrôle des droits,
  arrêt et reprise, `EINTR`, fautes du processeur traduites en signaux.
- **Fichiers** : arborescence en mémoire, `open`, `read`, `write`, `lseek`, `ftruncate`, `stat`, `fstat`,
  `access`, `link`, `symlink`, `readlink`, `lstat`, `lchown`, `unlink`, `rename`, `mkdir`, `rmdir`, lecture de répertoire, `chdir`, `getcwd`,
  droits, `chmod`, `fchmod`, propriétaires, `umask`, bit collant, `utime`, `dup`, `dup2`, `fcntl`.
- **Liens symboliques** : au plus 8 par résolution (`ELOOP`), en mémoire comme sur `/disque`.
- **Appels relatifs à un répertoire** : `openat`, `fstatat`, `mkdirat`, `mkfifoat`, `unlinkat`, `renameat`, `linkat`,
  `symlinkat`, `readlinkat`, `fchmodat`, `fchownat`, `faccessat`, `utimensat`, `futimens`, `fchdir`, `fdopendir`.
- **Bibliothèque** : `getline`, `fmemopen`, `open_memstream`, `scandir`, `psiginfo`, `locale_t` et fonctions `_l`.
- **C11 et divers** : `threads.h`, `stdatomic.h` (avec la chaîne croisée ; `c17` ne le compile pas), `uchar.h`,
  `stdalign.h`, `stdnoreturn.h`, `endian.h` ; `iconv` (US-ASCII, ISO-8859-1, UTF-8, UTF-16, UTF-32), `strfmon`
  (locale C), `ndbm.h` (format propre à ce système), `utmpx.h` (les programmes d'ouverture de session n'y
  écrivent pas), `wordexp` (par `/bin/sh`), flux larges (un caractère vaut un octet). `diff` accepte `-b`, `-c`,
  `-C`, `-e`, `-f`, `-r`, `-u`, `-U`. Le programme `essai_plus` essaie ces ajouts.
- **Mutex robustes** : `EOWNERDEAD` quand le propriétaire disparaît, entre fils comme entre processus.
- **Messages traduits** : `libintl.h` et fichiers `.mo`, choisis d'après `LANGUAGE`, `LC_ALL`, `LC_MESSAGES` et `LANG`.
- **Disque** : pilote IDE (mode programmé, disque maître du premier canal) et système de fichiers maison
  monté sur `/disque`, écrit immédiatement. Un disque vierge (premier bloc nul) est formaté ; tout autre
  contenu est laissé intact. 256 fichiers et dossiers, 2 Mo par fichier. Pas de journal : une coupure en
  cours d'écriture peut laisser le système de fichiers incohérent. Sans disque, le démarrage est inchangé.
- **Tubes** : `pipe` et FIFO, écritures atomiques jusqu'à `PIPE_BUF`, `SIGPIPE`, `O_NONBLOCK`.
- **Terminal** : série, écran VGA et clavier PS/2 ; mode canonique ou brut (`termios` réduit),
  Ctrl-C, Ctrl-\\, Ctrl-Z, Ctrl-D, `SIGTTIN`, `SIGTTOU`, `SIGHUP`.
- **IPC System V** : files de messages, ensembles de sémaphores (dont `SEM_UNDO`) et mémoire partagée,
  `ftok`, `ipcs` et `ipcrm`. 32 objets de chaque genre, 64 messages par file, 32 sémaphores par ensemble,
  2 Mo par segment.
- **Pseudo-terminaux** : `posix_openpt`, `grantpt`, `unlockpt`, `ptsname`, `ptsname_r` ; huit terminaux
  `/dev/pts/0` à `7`, avec la même discipline de ligne que la console, terminal de contrôle et raccrochage.
- **Identités et processus** : `setreuid`, `setregid`, `setresuid`, `setresgid`, `getresuid`, `getresgid`,
  `fchown`, `waitid`, `ppoll`, `fexecve` (exécutables ELF ; un script rend `ENOEXEC`).
- **Aléa** : `getentropy` utilise l'instruction `RDRAND` quand le processeur l'a. Sinon (processeur par défaut
  de QEMU), un repli mélange par SHA-256 les instants des entrées clavier et série et des opérations du disque
  (TSC, horloge). Il refuse (`EAGAIN`) avant 64 événements d'entrée. **Il est plus faible qu'un générateur
  matériel, n'estime pas l'entropie réelle et n'est pas audité** ; sous émulateur ou avec une entrée pilotée
  par une machine, ses instants peuvent être prévisibles.
- **Chiffrement** (pédagogique, **non audité**) : SHA-256, SHA-512, HMAC, PBKDF2, ChaCha20-Poly1305 dans
  `crypto/`, `sha256sum`, `sha512sum`, et `chiffre` (`secure/`) pour un fichier.
- **Comptes** : mots de passe salés et dérivés dans `/etc/shadow` (lisible par root seul), `passwd`, `su`,
  `login`. Les comptes sont livrés verrouillés ; `passwd` et `chiffre -c` exigent `getentropy`. La console
  reste un shell root sans mot de passe.
- **Paquets** : `paquet` (`packages/`), sans signature ni dépendances.
- **psh** : un second shell, avec historique et complétion ; sans contrôle des travaux, ni `trap`, ni `alias`.
- **pdp11** : émulateur du processeur PDP-11 qui exécute des programmes d'UNIX V7 (`pdp11 racine programme`).
  Les programmes de la V7 ne sont **pas** fournis : sans eux il ne sert qu'à vos propres programmes PDP-11.
- **Trace** : `trace commande` écrit les appels système de la commande et de ses fils ; une exécution set-uid
  l'arrête.
- **Utilisateur** : mini libc, init, shell écrit de zéro (tubes, redirections, structures, fonctions, `$(...)`,
  `jobs` `fg` `bg`), utilitaires réunis dans `boite`.

Essayé aussi dans Parallels (Intel, BIOS, sans port série) : démarrage et 59/59 essais.

## Ajouts récents

- Noyau : verrous d'enregistrement `fcntl` (avec `EDEADLK`), groupes supplémentaires, groupes de
  processus orphelins, `termios` (`VMIN`/`VTIME`, `tcflush`, `tcflow`, modes d'entrée).
- Libc : `FILE *` et `scanf`, `setjmp`/`sigsetjmp`, temps (`gmtime`, `mktime`, `strftime`, `TZ` sans heure
  d'été), `/etc/passwd` et `/etc/group`, `sysconf`/`pathconf`, `qsort`, `strtok`, `system`, locale `C`.

## Tâches différées

Un démon `cron`, lancé par init, exécute les travaux de `at`, `batch` et `crontab`. Il n'y a pas de courrier : la
sortie des travaux est ajoutée à `/var/mail/<utilisateur>`. `batch` lance au plus tôt (la charge n'est pas
mesurée) ; les fichiers `at.allow`, `at.deny`, `cron.allow` et `cron.deny` ne sont pas lus.

Projet d'apprentissage, incomplet.

Limites fixes : 64 processus, 128 fils d'exécution, 128 projections par processus, 32 descripteurs par processus, 512 inodes en mémoire et 256 sur disque, 2 Mo par fichier,
noms de 59 caractères, 16 Ko d'arguments, pile utilisateur de 128 Ko.

## Organisation

    sys/            noyau : amd64 (démarrage, interruptions), kern, vm, fs, net, dev, sys (k.h)
    bin/            sh, psh (second shell), et boite qui réunit les utilitaires
    sbin/           init
    usr.bin/        newgrp, outils de développement, c17, vi, ipcs, ipcrm, sommes, passwd, su, login, trace, pdp11
    usr.sbin/       planif (at, batch, crontab, cron)
    lib/            libc (avec crt0 et le script d'édition des liens), libm, libl, liby, libauth
    include/        en-têtes ; abi.h est partagé avec le noyau (numéros d'appels et de signaux, structures)
    etc/            fichiers installés dans /etc au démarrage
    stand/          configuration du chargeur de démarrage
    share/mk/       règles communes de construction
    release/        fabrication de l'ISO
    tools/          scripts de construction
    crypto/         primitives de chiffrement (pédagogiques, non auditées)
    secure/         chiffre, et comment le construire
    packages/       paquet
    tests/          programmes d'essai et pilotes QEMU
    cddl/ contrib/ libexec/ rescue/ targets/
                    sans contenu pour le moment (voir leur README)

Chaque commande et chaque bibliothèque a son dossier et son Makefile (`make -C bin/sh`). Les en-têtes
communs à plusieurs commandes d'un groupe sont à la racine du groupe.

La bibliothèque, le noyau, `boite`, `sh`, `vi` et `c17` sont découpés en petits fichiers d'après leurs
fonctions : `lib/libc/<thème>.c` inclut dans l'ordre les fichiers de `lib/libc/<thème>/`, et de même dans `sys/`.
Ces fragments ne se compilent pas seuls.

Les appels passent par `int 0x80` avec les registres 64 bits ; des binaires Linux ne tournent pas
pour autant sur ce noyau.


## Licence

MIT, voir [LICENSE](LICENSE). Les suites de tests citées (posixtestsuite, etc.) ne sont pas incluses et gardent
leurs propres licences. POSIX est une marque de l'IEEE.

## Manuel

`man nom` affiche la page d'une commande et `man -k mot` cherche dans les résumés. Les pages sont dans `share/man/man1` ; il y en a une pour chaque commande de `/bin` (hors programmes d'essai) et pour les commandes internes de `sh`.

## Démarrage UEFI

L'ISO démarre en BIOS et en UEFI. En UEFI le texte est dessiné par le noyau (`sys/dev/ecran.c`) avec sa propre police. Essayé dans QEMU seulement (`python3 tests/uefi.py`, 3/3), pas encore sur une vraie machine.

Le clavier et la souris USB (xHCI, `sys/dev/usb.c`) sont reconnus s'ils sont branchés sur la machine au démarrage, sans concentrateur ; `souris` affiche les mouvements. Essayé dans QEMU seulement.
