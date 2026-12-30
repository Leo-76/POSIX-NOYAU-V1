# POSIX-NOYAU

Noyau x86_64 pédagogique, écrit en C, qui offre à ses programmes les appels POSIX de base :
processus, fils d'exécution, mémoire partagée, fichiers, tubes, signaux, terminal. Il démarre sous QEMU jusqu'à un shell.
Il a aussi une petite pile IP (éteinte au démarrage, `ifconfig up`), ses outils de développement (`c17`, `as`, `ld`,
`make`...), des pilotes simples et des jeux.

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
make contrib                # contrib/ lié à la libc de V1 (voir docs/contrib.md)
```

Des programmes C d'exemple sont installés dans `/usr/share/examples` (sources dans `share/examples/`) et se
compilent dans le système avec `c17` et `make` ; son `README` dit comment.

Les autres commandes et les tâches différées sont dans [docs/commandes.md](docs/commandes.md).

La liste détaillée est dans [docs/fait.md](docs/fait.md), le shell dans [docs/shell.md](docs/shell.md) et les
résultats des essais dans [docs/essais.md](docs/essais.md).

Projet d'apprentissage, incomplet.

Limites fixes : 64 processus, 128 fils d'exécution, 128 projections par processus, 32 descripteurs par processus, 1 024 inodes en mémoire et 256 sur disque, 64 Mo par fichier en mémoire (2 Mo sur /disque),
noms de 59 caractères, 16 Ko d'arguments, pile utilisateur de 128 Ko.

## Organisation

    sys/            noyau : amd64 (démarrage, interruptions), kern, vm, fs, net, netinet, dev, sys (k.h)
    sys/bsd/ gnu/ xnu/  code noyau à la manière de BSD, de GNU Mach et de XNU, écrit ici (voir leurs README) ; V1 n'est compatible
                    binaire ni avec BSD, ni avec XNU, ni avec GNU Mach
    bin/            test, sh, psh (second shell), et boite qui réunit les utilitaires
    sbin/           init, disques, rcorder
    usr.bin/        newgrp, outils de développement, c17, as, ld, vi, réseau, commandes à la manière de la V7, pdp11...,
                    fmt, install, getent et les autres outils listés dans docs/commandes.md
    gnu/ xnu/ bsd/  commandes à la manière de GNU, de Darwin et de BSD (code à nous)
    games/          jeux sur terminal
    share/          pages de manuel, fuseaux horaires, locales, claviers, programmes d'exemple
    usr.sbin/       planif (at, batch, crontab, cron), compta, pciconf, mtree, sysrc, periodic, newsyslog
    lib/            libc (avec crt0 et le script d'édition des liens), libm, libl, liby, libauth, libcodec, libjson,
                    libini, libreseau, libson, libv7, libutil, libsbuf, libmd, libexecinfo,
                    libcalendar, libfetch
    include/        en-têtes ; abi.h est partagé avec le noyau (numéros d'appels et de signaux, structures)
    etc/            fichiers installés dans /etc au démarrage
    stand/          configuration du chargeur de démarrage
    docs/           ce qui est fait, le shell, les essais
    share/mk/       règles communes de construction
    release/        fabrication de l'ISO
    tools/          scripts de construction
    crypto/         primitives de chiffrement (pédagogiques, non auditées)
    secure/         chiffre, et comment le construire
    packages/       paquet
    tests/          programmes d'essai et pilotes QEMU
    libexec/        getty, atrun, fingerd, mail.local (installés dans /usr/libexec)
    rescue/         commandes de secours (/rescue), refaites des sources de bin/ et sbin/
    cddl/           dtrace, comptage des appels système ; code à nous sous licence MIT, pas sous CDDL
    targets/        cibles de construction : amd64, iso, test
    contrib/        sans contenu pour le moment (voir son README)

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
