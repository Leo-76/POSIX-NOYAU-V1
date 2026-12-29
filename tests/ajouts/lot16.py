# lot 16 : libexec, rescue et cddl
essai("libexec : quatre programmes, executables", "ls /usr/libexec; test -x /usr/libexec/getty && test ! -e /bin/getty",
      "atrun", "fingerd", "getty", "mail.local")
essai("atrun : execute un travail echu quand cron est arrete",
      "service cron stop; echo 'echo fait-$((6*7)) >/tmp/atr' | at now; sleep 1; test ! -e /tmp/atr && /usr/libexec/atrun; sleep 2; cat /tmp/atr; at -l; echo r=$?; service cron start", "fait-42", "cron arrete", "cron lance")
essai("atrun : reserve a root", "su -c /usr/libexec/atrun invite", "reserve a root", code=1)
essai("mail.local : depose, mailx relit",
      "printf 'bonjour\\nDe faux\\n' | /usr/libexec/mail.local -f essai invite; cat /var/mail/invite; mailx -H -u invite; ls -l /var/mail/invite; rm /var/mail/invite",
      "De essai, le ", "bonjour", ">De faux", "invite")
essai("mail.local : utilisateur inconnu", "echo x | /usr/libexec/mail.local nexiste", "utilisateur inconnu", code=67)
essai("mail.local : reserve a root", "su -c 'echo x | /usr/libexec/mail.local root' invite", "reserve a root", code=77)
essai("fingerd : fiche d'un compte sur l'entree", "echo invite | /usr/libexec/fingerd", "Compte : invite", "/home/invite", "pas connecte")
essai("fingerd : sessions ouvertes", "echo | /usr/libexec/fingerd", "root", "console")
essai("fingerd : relais refuse", "echo a@b | /usr/libexec/fingerd", "relais refuse")
essai("fingerd : en TCP sur la boucle locale",
      "/usr/libexec/fingerd -p 7979 & f=$!; sleep 1; echo root | nc -w 2 127.0.0.1 7979; echo nexiste | nc -w 2 127.0.0.1 7979; ps -o user,comm | grep fingerd; kill $f",
      "Compte : root", "nexiste : utilisateur inconnu", "65534", delai=60)
