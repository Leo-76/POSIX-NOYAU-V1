# Noyau OSP : fichiers, familles et équivalents Linux / XNU

Les colonnes « équivalent » indiquent où le même rôle est tenu ailleurs. Ce n'est pas du code repris,
et ces chemins n'ont pas été vérifiés fichier par fichier dans les sources de Linux et de XNU.

## 1. Noyau (`kernel/`, environ 2 600 lignes)

| Famille | Fichier OSP | Lignes | Rôle | Équivalent Linux | Équivalent XNU |
|---|---|---:|---|---|---|
| Démarrage | `boot.S` | 76 | Multiboot, passage en 64 bits | `arch/x86/boot/header.S`, `arch/x86/boot/compressed/head_64.S` | `osfmk/x86_64/start.s` |
| | `main.c` | 163 | initialisation, interruptions, horloge, premier processus | `init/main.c` (`start_kernel`), `arch/x86/kernel/irq.c`, `kernel/time/` | `osfmk/kern/startup.c` (`kernel_bootstrap`), `bsd/kern/bsd_init.c` |
| | `menu.c` | 90 | menu de démarrage | GRUB ou systemd-boot (hors noyau) | `boot.efi` (hors noyau) |
| | `linker.ld` | 9 | placement du noyau en mémoire | `arch/x86/kernel/vmlinux.lds.S` | scripts de liaison dans `osfmk/conf/` |
| Mémoire | `mm.c` | 121 | pages et espaces d'adressage | `mm/page_alloc.c`, `mm/mmap.c`, `mm/memory.c` | `osfmk/vm/` (`vm_map.c`, `vm_page.c`) |
| Processus | `proc.c` | 193 | table des processus, ordonnanceur, `fork`, `exit`, `wait` | `kernel/sched/core.c`, `kernel/fork.c`, `kernel/exit.c`, `kernel/pid.c` | `osfmk/kern/sched_prim.c`, `osfmk/kern/task.c`, `bsd/kern/kern_fork.c`, `bsd/kern/kern_exit.c`, `bsd/kern/kern_proc.c` |
| | `exec.c` | 136 | chargement ELF et scripts `#!` | `fs/exec.c`, `fs/binfmt_elf.c`, `fs/binfmt_script.c` | `bsd/kern/kern_exec.c`, `bsd/kern/mach_loader.c` (Mach-O) |
| | `trap.S` | 96 | entrées d'interruption, changement de contexte | `arch/x86/entry/entry_64.S`, `arch/x86/kernel/process_64.c` | `osfmk/x86_64/idt64.s`, changement de contexte dans `osfmk/i386/` |
| Appels système | `syscall.c` | 310 | aiguillage des appels | `arch/x86/entry/syscall_64.c`, `kernel/sys.c` | `bsd/dev/i386/systemcalls.c` (`unix_syscall`), `bsd/kern/syscalls.master` |
| Signaux et temps | `signal.c` | 154 | signaux et contrôle des travaux | `kernel/signal.c`, `drivers/tty/n_tty.c`, `kernel/sys.c` | `bsd/kern/kern_sig.c`, `bsd/kern/tty.c` |
| | `temps.c` | 169 | minuteurs, pile de signal, ordonnancement | `kernel/time/itimer.c`, `kernel/time/posix-timers.c`, `sigaltstack` dans `kernel/signal.c` | `bsd/kern/kern_time.c`, `osfmk/kern/timer_call.c`, `sigaltstack` dans `bsd/kern/kern_sig.c` |
| Fichiers | `fs.c` | 320 | système de fichiers en mémoire | `fs/ramfs/`, `mm/shmem.c` (tmpfs), `init/initramfs.c` | `bsd/vfs/`, `bsd/miscfs/` |
| | `file.c` | 210 | descripteurs, tubes, FIFO | `fs/file.c`, `fs/fcntl.c`, `fs/pipe.c` | `bsd/kern/kern_descrip.c`, `bsd/kern/sys_pipe.c` |
| | `select.c` | 47 | `select` et `pselect` | `fs/select.c` (`epoll` dans `fs/eventpoll.c`) | `bsd/kern/sys_generic.c` (`kqueue` dans `kern_event.c`) |
| | `verrou.c` | 84 | verrous `fcntl` | `fs/locks.c` | `bsd/kern/kern_lockf.c` |
| Terminal | `tty.c` | 247 | écran VGA, clavier PS/2, série | `drivers/tty/vt/`, `drivers/input/serio/i8042.c`, `drivers/tty/serial/` | `bsd/kern/tty.c`, `bsd/kern/tty_pty.c`, pilotes dans `iokit/` (IOHIDFamily pour le clavier) |
| | `claviers.h` | 7 | tables AZERTY et QWERTY | `drivers/input/keyboard/`, keymaps de la console, XKB (`symbols/fr`) | dispositions en espace utilisateur (`/System/Library/Keyboard Layouts`) |
| Commun | `k.h` | 137 | déclarations internes | `include/linux/*.h` | `osfmk/kern/*.h`, `bsd/sys/*.h` |
| | `lib.c` | 46 | fonctions de base | `lib/string.c`, `lib/vsprintf.c` | `libkern/`, `libsa/` |

## 2. Programmes et bibliothèque (`user/`, `include/`)

| Famille | Fichier OSP | Lignes | Rôle | Équivalent Linux (distributions) | Équivalent macOS (XNU) |
|---|---|---:|---|---|---|
| Interface | `include/abi.h` | 227 | types et constantes partagés avec le noyau | `include/uapi/linux/` et en-têtes de la libc | `bsd/sys/`, `EXTERNAL_HEADERS/` |
| Shell | `bin/sh.c` | 1595 | le shell OSP | bash, dash, zsh | bash (mode POSIX) pour `/bin/sh`, zsh par défaut |
| Commandes | `bin/init.c` | 19 | premier processus, relance le shell | systemd, sysvinit, OpenRC | launchd |
| | `bin/boite.c` | 136 | `ls`, `cat`, `uname`, `grep`, etc. | GNU coreutils, grep, busybox | outils BSD (`file_cmds`, `shell_cmds`) |
| Essais internes | `bin/essais.c` | 503 | essais des appels POSIX | LTP, `tools/testing/selftests` | libdarwintest |
| | `bin/essais_guide.h` | 162 | essais complémentaires | idem | idem |
| Bibliothèque C | `libc.c`, `libc2.c`, `libc3.c` | 331, 587, 110 | base, flux, chaînes, temps, comptes | glibc, musl | Libsystem (libc issue de FreeBSD) |
| | `crt0.S`, `setjmp.S`, `user.ld` | 56 | démarrage des programmes, sauts, placement | `csu/` de glibc, `sysdeps/*/setjmp.S` | crt et setjmp de Libsystem |
| En-têtes | `include/*.h` | | en-têtes standard | `/usr/include` (glibc ou musl) | `/usr/include` (SDK macOS) |

## 3. Construction, essais et documents

| Famille | Fichiers OSP | Équivalent Linux | Équivalent XNU / macOS |
|---|---|---|---|
| Construction | `Makefile`, `iso/construire.sh`, `iso/grub.cfg` | Kbuild, `grub-mkrescue`, `xorriso` | `xcodebuild`, Makefiles de XNU, `kmutil` |
| Essais sous QEMU | `tests/essais.py`, `shell.py`, `clavier.py`, etc. | virtme-ng, kselftest, kvm-unit-tests | pas d'équivalent public standard |
| Mesure POSIX | `tests/pts/` | Open POSIX Test Suite, LTP | pas d'équivalent officiel |
| Documents | `README.md`, `captures/*.png` | `Documentation/`, pages man | pages man, documentation Apple Developer |
