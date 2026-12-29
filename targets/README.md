# targets

Les cibles de construction, incluses par le Makefile principal et par `share/mk`. Les noms du rangement
suivent FreeBSD, le contenu est celui de V1.

- `amd64/toolchain.mk` : compilateur croise et options du processeur (inclus par `share/mk/bsd.own.mk`).
- `amd64/qemu.mk` : `make run` et `make run-disque`.
- `pseudo/iso.mk` : `make iso` (le travail est dans `release/`).
- `pseudo/test.mk` : `make test`.

V1 ne construit que pour x86_64. La construction par repertoires et dependances de FreeBSD (DIRDEPS,
fichiers `Makefile.depend`) n'est pas faite.
