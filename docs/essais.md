# Essais

| Essai | Contenu | Résultat au 28/12/2026 |
|---|---|---|
| `essais` (dans le noyau) | 74 essais : processus, fichiers, tubes, signaux, mémoire, fils, sémaphores, messages, aio | 74/74 |
| `tests/shell.py` | 712 essais du shell (dont les programmes `essai_if`, 65 contrôles, et `essai_fp`, 61 contrôles sur les nombres à virgule et l'horloge du processeur, et `essai_vi`, 146 contrôles sur `vi`, `ex`, terminfo et curses, et `essai_reseau`, 101 contrôles sur les prises, et `essai_base`, 49 contrôles sur `getopt`, `popen`, chaînes, nombres, dates et comptes, et `essai_c17`, 52 contrôles du compilateur, et `essai_devt`, 33 contrôles des outils de développement, et `essai_plus`, 33 contrôles, et `essai_noyau`, 83 contrôles du noyau, puis `ipcs` et `ipcrm`) et des utilitaires, 12 de l'édition de ligne | 724/724 (`-kernel` ; ISO non relancée) |
| `tests/essais.py` | les 74, plus 24 contrôles du terminal, des travaux et du shell | 98/98 (`-kernel` et ISO) |
| `tests/securite.py` | `passwd`, `su`, `login` et `chiffre` sans `RDRAND` (aléa de repli) et avec (`--max`) | 28/28 et 25/25 (`-kernel` et ISO) |
| `tests/systeme.py` | `fc`, `crontab` et exécution par `cron` | 19/19 (`-kernel` et ISO) |
| `tests/disque.py` | écriture, redémarrage, relecture ; disque inconnu laissé intact | 7/7 (`-kernel` et ISO) |
| `tests/clavier.py` | démarrage de l'ISO et saisie au clavier AZERTY | 3/3 |
| `tests/sans_serie.py` | démarrage sans port série (cas de Parallels) | 1/1 |
| `tests/ajouts.py` | bibliothèques, matériel, commandes V7, jeux, réseau (avec pertes de paquets), `as`, `ld`, disques, comptabilité, mise au point, documents, liaisons et Fortran | 231/231 (`-kernel` et ISO) |
| `tests/uefi.py` | démarrage UEFI et affichage graphique | 3/3 |

Après les ajouts sur les droits, les terminaux et le réseau (29/12, `-kernel`) : `tests/ajouts.py` 241/241 (dont 16
contrôles de `tests/ajouts/lot_systeme.py` ; `essai_systeme` y fait 40 contrôles ; l'essai UEFI est sauté sans ISO),
`tests/shell.py` 653/653 et 12/12, `tests/essais.py` 98/98, `tests/securite.py` 28/28, `tests/systeme.py` 19/19.

`tests/clavier.py`, `tests/sans_serie.py` et `tests/securite.py --max` n'ont pas été relancés le 28/12 : leurs chiffres
sont ceux du 26/12.

Après le retrait des bits set-uid par `mmap`, le nom de connexion tenu par le noyau, `init` (`/etc/rc`, `getty`,
`BOOT_TIME`), les réglages de sortie des terminaux, le client DNS et la boucle locale IPv6 (29/12, `-kernel`) :
`tests/shell.py` 698/698 et 12/12, `tests/essais.py` 98/98, `tests/ajouts.py` 241/241 (`essai_systeme` y fait
85 contrôles, `essai_reseau` 101), `tests/securite.py` 28/28, `tests/systeme.py` 26/26. L'ISO n'a pas été
reconstruite ni essayée.

Après `sys/gnu/linux` (29/12, `-kernel`) : `essai_lib` 310/310, `tests/ajouts.py` 247/247 (essai UEFI sauté sans ISO),
`tests/shell.py` 698/698 et 12/12, `tests/securite.py` 28/28, `tests/systeme.py` 26/26. L'ISO n'a pas été
reconstruite ni essayée. `sendmmsg`, `recvmmsg`, `epoll` et les attentes ne sont essayés que sur la prise locale et les
tubes ; `timerfd` avec `TFD_TIMER_ABSTIME`, `epoll_pwait`, `signalfd` avec `poll` et les erreurs de mémoire saturée ne
le sont pas.

Testé sous QEMU en émulation seulement (macOS et Linux). **Ni matériel réel, ni Parallels, ni VirtualBox.**

Compléments de `c17` (29/12, `-kernel`) : `essai_c17` 52/52. Un programme de `tests/c17/` par point, compilé et
lancé sous le système : `ancien.c` 12/12 (définitions à l'ancienne, `const`/`volatile` dans `_Generic`),
`variable.c` 15/15 (tableaux de taille variable), `fils_locaux.c` 15/15 (`_Thread_local`, `<threads.h>`),
`atomiques.c` 13/13 (quatre fils), `assembleur.c` 16/16, `etendu.c` 26/26 (`long double`), `complexe.c` 21/21,
`tgmath.c` 12/12. Non essayé : le mélange d'objets compilés par `gcc` et par `c17` qui se passent des
`long double` ou des `_Complex`.

Après les ajouts de `sys/xnu` et `xnu/` (horloges, sémaphores, tâches, régions, `sysctlbyname`, cinq commandes ;
29/12, `-kernel`) : `tests/shell.py` 710/710 et 12/12, `tests/ajouts.py` 241/241 (`essai_lib` y fait 293 contrôles),
`tests/essais.py` 98/98. `tests/securite.py` et `tests/systeme.py` n'ont pas été relancés ; l'ISO non plus.

Ajouts de `sys/bsd` (29/12, `-kernel`) : `essai_lib` 321/321, dont 76 contrôles de `tests/essai_lib/essais_bsd.h`
(rfork, close_range, procctl, ktrace, _umtx_op, sysctlbyname, kinfo), et six essais des commandes `ktrace`, `kdump`,
`proccontrol`, `procstat` et `sysctl` à la fin de `tests/ajouts/lot3.py`. ISO non reconstruite.

Passe complète après ces ajouts (29/12, `-kernel`) : `tests/shell.py` 698/698 et 12/12, `tests/essais.py` 98/98,
`tests/ajouts.py` 247/247, `tests/systeme.py` 26/26, `tests/securite.py` 28/28.

Après les ajouts rangés comme chez BSD (29/12, `-kernel`) : `tests/shell.py` 724/724 et 12/12, `tests/essais.py`
98/98, `tests/ajouts.py` 293/293 (dont 40 de `tests/ajouts/lot16.py` à `lot18.py` ; UEFI sauté sans ISO),
`tests/securite.py` 28/28, `tests/systeme.py` 26/26. ISO non reconstruite.
Après `libexec/`, `rescue/`, `targets/` et `cddl/` (29/12) : avec `-kernel`, `make test` passe (`tests/essais.py`
98/98, `tests/disque.py` 7/7, `tests/systeme.py` 26/26, `tests/ajouts.py` 276/276 dont les essais de
`tests/ajouts/lot16.py`), `tests/shell.py` 724/724 et 12/12, `tests/securite.py` 28/28 ; `make iso` construit
l'image, et avec elle `tests/essais.py` 98/98 et `tests/ajouts.py` 276/276. Toujours sous QEMU seulement.

Programmes d'exemple (30/12, `share/examples`) : `tests/ajouts/lot_exemples.py` les compile avec `c17` et `make` dans le
système et les lance. `tests/ajouts.py` 352/352, `tests/shell.py` 724/724 et 12/12, `tests/essais.py` 98/98, `tests/disque.py`
7/7, `tests/systeme.py` 26/26, `tests/securite.py` 28/28, `tests/sans_serie.py`, `tests/clavier.py`,
`tests/clavier_menu.py` et `tests/uefi.py` 3/3 passent, sous QEMU seulement.
