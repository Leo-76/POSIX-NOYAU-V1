# contrib

Du code qui a sa propre construction. `make`, `make iso` et les essais de V1 ne le compilent pas.

`make contrib` le compile avec la chaîne croisée et le lie à la bibliothèque de V1, dans `build/contrib/` ; ce qui
ne passe pas est listé avec la raison dans [docs/contrib.md](../docs/contrib.md). Les en-têtes de
`targets/contrib/` ajoutent, pour cette cible seulement, des définitions que ceux de V1 n'ont pas (`wchar_t` dans
`<stddef.h>`, `ptrdiff_t`, `dev_t`, `S_IRWXU`, `LLONG_MIN`...). `syscall()` n'y admet que les appels que la libc de V1
passe tels quels au noyau, avec trois arguments au plus.

Exécution dans V1 (30/12, QEMU, programmes copiés à la main, hors des essais automatiques) : les 13 essais de
`bsd43/` et les 15 de `bsd-kernel/` passent (`test_ffs` demande un dossier `build/` là où on le lance) ; ceux de
`pile-tcpip/` donnent 187/189 (lignes 155 et 159, des transferts avec pertes ; 189/189 sur macOS, cause non
cherchée). Les programmes liés de `v-17/`, `v-24/` et `v-bsd/` n'ont pas été lancés.

- `v-17/` : des fonctions et des utilitaires de POSIX.1-2017 pour Linux x86-64, du même auteur
  que V1, avec leurs essais (voir son README).
- `v-24/` : des fonctions de POSIX.1-2024 pour Linux x86-64, préfixées `px_`, du même auteur
  que V1, sous la licence MIT de V1. Elles sont écrites pour le noyau Linux et la glibc : la construction de V1
  ne les compile pas et le noyau ne les utilise pas. Voir leur README.
- `bsd-kernel/` : des modèles en espace utilisateur de mécanismes d'un noyau de type FreeBSD,
  du même auteur que V1, avec leurs essais (`make check`). La construction de V1 ne les compile pas
  et le noyau ne les utilise pas. Voir leur README.
- `pile-tcpip/` : une pile TCP/IP (ARP, IPv4, ICMP, UDP, TCP) en programme ordinaire, du même auteur
  que V1. `make test` passe aussi sur macOS ; le programme `pile` demande les en-têtes de Linux. La
  construction de V1 ne la compile pas et le noyau ne l'utilise pas. Voir son README.
- `bsd43/` : des mécanismes dans l'esprit de 4.3BSD et 4.4BSD, en programmes ordinaires, du même
  auteur que V1, avec leurs essais (`make`). La construction de V1 ne les compile pas.
- `v-bsd/` : les programmes et exercices d'*Advanced Programming in the UNIX Environment* (3e édition)
  réécrits par le même auteur que V1, pour Linux ; le livre n'est ni copié ni inclus. La construction de V1
  ne les compile pas. Voir leur README.
- `zlib/` : **code tiers**, zlib 1.4 de Jean-loup Gailly et Mark Adler, sous la licence zlib (voir
  `zlib/LICENSE`), non modifié. La licence MIT du dépôt ne s'applique pas à ce dossier.
