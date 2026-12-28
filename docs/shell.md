# Le shell

Aucun émulateur ni code de shell repris : `bin/sh/sh.c` s'exécute directement sur le noyau.

- `if`, `while`, `until`, `for`, `case`, `{ }`, `( )`, fonctions, `local`, `return`, `break`, `continue`
- `$(...)`, `$((...))`, `${v:-m}` `${v%m}` `${v##m}` `${#v}`, `"$@"`, documents en ligne
- `ulimit -f`, `hash`, `fc`
- `test` / `[`, `read`, `printf`, `trap`, `shift`, `eval`, `.`, `getopts`, `alias`, `times`, `set -e -u -x -f -C -a -n -o`
- flèches, historique, recherche Ctrl-R, complétion par Tab, Ctrl-A E U K C D
- utilitaires (options usuelles seulement) : `sort`, `uniq`, `cut`, `tr`, `head`, `tail`, `nl`, `grep`, `sed`, `expr`,
  `find`, `xargs`, `cmp`, `od`, `date`, `du`, `tee`, `seq`, `basename`, `dirname`, `which`, `sync`, `chown`,
  `chgrp`, `comm`, `join`, `paste`, `split`, `tty`, `cksum`, `dd`, `diff` (format normal seulement), `ps` ; `ls`, `cp`, `rm` et `mv` avec les options de POSIX les plus courantes, `fold`, `cal`, `logname`, `nohup`, `more`, `stty`,
  `file`, `pathchk`, `getconf`, `time`, `uuencode`, `uudecode`, `strings`, `tsort`, `expand`, `unexpand`, `asa`, `logger`, `locale`, `mesg`, `kill`, `printf`, `pr`,
  `ed`, `bc`, `pax` (archives ustar), `link`, `unlink`, `what`, `csplit`, `compress`, `uncompress`, `zcat`,
  `id`, `df`, `nice`, `renice`, `fuser`, `newgrp`, `at`, `batch`, `crontab`
- `vi`, `view` et `ex` (écrits pour ce système) ; `tput`, `tabs`, `tic`, `infocmp`, `untic`
- nouveautés de POSIX.1-2024 : `readlink`, `realpath`, `timeout`, `gettext`, `ngettext`, `msgfmt`, `xgettext` ;
  `ln -s`, `mkdir -p -m`.
