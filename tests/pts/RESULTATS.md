# posixtestsuite 1.5.2 sur POSIX-NOYAU (QEMU)

1673 programmes.

| etape | construits | PASS | FAIL | UNRESOLVED | delai |
|---|--:|--:|--:|--:|--:|
| 1 (depart) | 294 | 237 | 1 | 2 | 0 |
| 2 (bibliotheque, horloges) | 471 | 403 | 6 | 11 | 0 |
| 3 (signaux, minuteurs, select) | 741 | 646 | 12 | 15 | 1 |
| 5 (memoire partagee, fils) | 1242 | 1093 | 23 | 39 | 1 |
| 6 (semaphores, messages, aio) | 1634 | 1395 | 75 | 48 | 1 |
| 8 (shell, utilitaires, disque) | 1634 | 1399 | 69 | 48 | 3 |
| 9 corrections TEST-POSIX | 1642 | 1428 | 48 | 48 | 2 |
| 10 commandes et en-têtes, lot système | 1648 | 1460 | 20 | 51 | 1 |
| 11 liens symboliques, nouveautés 2024 | 1648 | 1458 | 20 | 51 | 3 |
| 12 appels at, flux mémoire, mutex robustes | 1648 | 1459 | 20 | 51 | 2 |
| 13 nombres à virgule | 1657 | 1455 | 25 | 59 | 2 |
| 14 vi, curses | 1657 | 1466 | 21 | 52 | 2 |
| 15 réseau : AF_UNIX et boucle locale | 1657 | 1466 | 20 | 52 | 2 |
| 16 fonctions courantes | 1657 | 1467 | 20 | 53 | 2 |
