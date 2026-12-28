# contrib

Du code qui a sa propre construction et que V1 ne compile pas.

- `function-posix-17/` : des fonctions et des utilitaires de POSIX.1-2017 pour Linux x86-64, du même auteur
  que V1, avec leurs essais (voir son README).
- `function-posix-24/` : des fonctions de POSIX.1-2024 pour Linux x86-64, préfixées `px_`, du même auteur
  que V1, sous la licence MIT de V1. Elles s'appuient sur le noyau Linux et la glibc : la construction de V1
  ne les compile pas et le noyau ne les utilise pas. Voir leur README.
