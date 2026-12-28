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
```

## Autres commandes

- à la manière d'UNIX V7 : `banner`, `rev`, `col`, `cb`, `look`, `lorder`, `ptx`, `deroff`, `roff`, `nroff`, `typo`,
  `diff3`, `egrep`, `fgrep`, `factor`, `primes`, `sum`, `size`, `units`, `dc`, `bas`, `cc`, `wall`, `write`, `who`,
  `mail`, `quot`, `calendar`, `tar`, `crypt`, `graph`, `plot`, `spline`
- développement : `c17`, `as`, `ld`, `make`, `lex`, `yacc`, `awk`, `m4`, `patch`, `ar`, `nm`, `strip`
- réseau : `ifconfig`, `nc`, `ping`
- comptabilité et état : `accton`, `sa`, `ac`, `last`, `pstat`, `iostat`
- mise au point : `adb` (points d'arrêt, pas à pas, sans désassembleur), `prof`, `lint`
- documents : `spell`, `tbl`, `eqn`, `troff` (PostScript), `refer`, avec `nroff` et `deroff`
- liaisons et leçons : `cu` (second port série), `uucp` et `uucpd`, `learn`
- Fortran : `f77` (un sous-ensemble de Fortran 77, par `as` et `ld`) et `ratfor`
- disques : `mkfs`, `mount`, `umount`, `mknod`, `icheck`, `dcheck`, `ncheck`, `clri`, `dump`, `restor`
- jeux : `jeux` en donne la liste (`chess`, `checkers`, `backgammon`, `reversi`, `grotte`...)

La liste détaillée est dans [docs/fait.md](docs/fait.md), le shell dans [docs/shell.md](docs/shell.md) et les
résultats des essais dans [docs/essais.md](docs/essais.md).

## Tâches différées

Un démon `cron`, lancé par init, exécute les travaux de `at`, `batch` et `crontab`. La sortie des travaux n'est pas envoyée par `mail` : elle est ajoutée à `/var/mail/<utilisateur>`. `batch` lance au plus tôt (la charge n'est pas
mesurée) ; les fichiers `at.allow`, `at.deny`, `cron.allow` et `cron.deny` ne sont pas lus.

Projet d'apprentissage, incomplet.

Limites fixes : 64 processus, 128 fils d'exécution, 128 projections par processus, 32 descripteurs par processus, 512 inodes en mémoire et 256 sur disque, 2 Mo par fichier,
noms de 59 caractères, 16 Ko d'arguments, pile utilisateur de 128 Ko.

## Organisation

    sys/            noyau : amd64 (démarrage, interruptions), kern, vm, fs, net, netinet, dev, sys (k.h)
    sys/bsd/        code noyau à la manière de BSD, écrit ici (voir son README) ; V1 n'est compatible
                    binaire ni avec BSD, ni avec XNU, ni avec GNU Mach
    bin/            sh, psh (second shell), et boite qui réunit les utilitaires
    sbin/           init
    usr.bin/        newgrp, outils de développement, c17, as, ld, vi, réseau, commandes à la manière de la V7, pdp11...
    gnu/ xnu/ bsd/  commandes à la manière de GNU, de Darwin et de BSD (code à nous)
    games/          jeux sur terminal
    share/          pages de manuel, fuseaux horaires, locales, claviers
    usr.sbin/       planif (at, batch, crontab, cron)
    lib/            libc (avec crt0 et le script d'édition des liens), libm, libl, liby, libauth, libcodec, libjson,
                    libini, libreseau, libson, libv7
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
