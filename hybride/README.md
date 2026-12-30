# hybride/

Programmes du noyau de `sys/hybride/`, rangés comme `bsd/`, `gnu/` et `xnu/`.
Tous sont installés dans `/bin` du système.

| Dossier | Contenu |
| --- | --- |
| `bin/` | shell et commandes de base |
| `sbin/` | init, arret, dmesg, ping |
| `usr.bin/` | clear, wc, http, etat |
| `lib/libu/` | appels système, `printf`, démarrage et script de l'édition de liens |
| `share/man/` | pages de manuel |
| `tests/` | programme d'essais lancé par `make -C sys/hybride test` |

`make -C hybride` construit les programmes ; ils sont incorporés au noyau.

Après une mise à jour qui déplace des fichiers : `make -C sys/hybride clean` avant de reconstruire.
