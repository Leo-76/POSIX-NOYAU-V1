# zlib 1.4

**Code tiers** : zlib, (C) 1995-2026 Jean-loup Gailly et Mark Adler, sous la licence zlib (voir
`LICENSE`), et non sous la licence MIT du reste du dépôt.

Pris de l'archive `zlib-1.4.tar.gz` (SHA-256
`02dd159783677a749c04adbdd02b55b8a2bcc7e054f51b76b549199a916ad584`) : les sources de la bibliothèque,
`LICENSE` et `test/example.c`. **Aucun fichier modifié** ; seuls ce README et le Makefile sont ajoutés.

    make -C contrib/zlib          # build/contrib/zlib/libz.a et example
    python3 tests/contrib_zlib.py         # lance example dans V1 sous QEMU (après make)

`make`, `make iso` et le CD ne contiennent pas zlib.
