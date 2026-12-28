# lot 1 : man, pages de manuel, fuseaux, locales, claviers

essai("man affiche une page", "man ls | cat", "ls - lister des fichiers", "SYNOPSIS", "OPTIONS")
essai("man de deux pages", "man cd pwd | cat", "change de dossier", "repertoire courant")
essai("man -k sans casse", "man -k ARCHIVE", "pax - archiver des fichiers", "ar - gerer des archives")
essai("man : page inconnue", "man nexistepas", "pas de page pour nexistepas", code=1)
essai("une page pour chaque commande de /bin",
      "n=0; for f in /bin/*; do c=${f##*/}; case $c in essai*) continue;; esac; "
      "[ -f /usr/share/man/man1/$c.1 ] || { echo SANS $c; n=$((n+1)); }; done; echo manquantes=$n", "manquantes=0", delai=120)
essai("une page pour chaque commande interne du shell",
      "n=0; for c in cd export set test trap read ulimit fc hash history getopts "
      "alias jobs fg bg wait umask command type eval exec shift return break continue times unset readonly; do "
      "[ -f /usr/share/man/man1/$c.1 ] || n=$((n+1)); done; echo manquantes=$n", "manquantes=0", delai=60)
essai("il reste des inodes apres l'installation", "i=0; while [ $i -lt 300 ]; do >/tmp/i$i || break; i=$((i+1)); done; rm /tmp/i*; echo crees=$i", "crees=300", delai=90)

essai("tzsel : Paris", "tzsel Europe/Paris", "TZ=CET-1", "heure d'ete non prise en compte")
essai("tzsel : la valeur sert a date",
      "TZ=UTC0 date +%H >/tmp/u; TZ=$(tzsel Asia/Tokyo | cut -c 4-) date +%H >/tmp/j; "
      "echo ecart=$(( ($(cat /tmp/j | sed 's/^0//') - $(cat /tmp/u | sed 's/^0//') + 24) % 24 ))", "ecart=9")
essai("tzsel -l", "tzsel -l Pacific", "Pacific/Tahiti", "Pacific/Noumea")
essai("tzsel : decalage non entier", "tzsel Asia/Kolkata", "non entier", code=1)
essai("tzsel : zone inconnue", "tzsel Mars/Olympus", "zone inconnue", code=1)

essai("ldate en francais", "TZ=UTC0 ldate -t 0", "jeudi 1 janvier 1970 00:00:00")
essai("ldate en allemand, format", "TZ=UTC0 ldate -l de_DE -t 86400 '+%a %d. %B'", "Fr 02. Januar")
essai("ldate en anglais", "TZ=UTC0 ldate -l en_US -t 0", "Thursday, January 1, 1970")
essai("ldate -n francais", "ldate -n 1234567.5", "1 234 567,5")
essai("ldate -n allemand negatif", "ldate -l de_DE -n -1000", "-1.000")
essai("ldate -n refuse un texte", "ldate -n 12a", "nombre incorrect", code=2)
essai("ldate -a", "ldate -a", "es_ES", "it_IT")
essai("ldate : locale inconnue", "ldate -l xx_XX", "locale inconnue", code=1)

essai("kbdmap -l", "kbdmap -l", "dvorak", "de", "be")
essai("kbdmap : toutes les dispositions se lisent",
      "n=0; for k in $(kbdmap -l); do kbdmap $k >/dev/null || n=$((n+1)); done; echo fautes=$n", "fautes=0")
essai("kbdmap de : y et z echanges", "kbdmap de | grep '^21 '", "z     Z")
essai("kbdmap inconnu", "kbdmap xx", "disposition inconnue", code=1)
