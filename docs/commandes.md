# Commandes et tâches différées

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

## Tâches différées

Un démon `cron`, lancé par init, exécute les travaux de `at`, `batch` et `crontab`. La sortie des travaux n'est pas envoyée par `mail` : elle est ajoutée à `/var/mail/<utilisateur>`. `batch` lance au plus tôt (la charge n'est pas
mesurée) ; les fichiers `at.allow`, `at.deny`, `cron.allow` et `cron.deny` ne sont pas lus.
