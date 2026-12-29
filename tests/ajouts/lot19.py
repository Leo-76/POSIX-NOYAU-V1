# lot 19 : libexec, rescue et cddl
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

essai("rescue : liens et aiguillage", "ls /rescue; /rescue/rescue echo ok-$((3+4)); /rescue/sh -c 'echo sh-$((1+1))'",
      "rescue", "mount", "boite", "ok-7", "sh-2")
essai("rescue : sans commande", "/rescue/rescue", "usage", code=2)
essai("rescue : /bin deplace, on le remet",
      "/rescue/sh -c 'PATH=/rescue; mv /bin /bin.perdu; test ! -e /bin/ls && echo plus-de-bin; ls /bin.perdu/sh; uname; mv /bin.perdu /bin'; ls /bin/sh",
      "plus-de-bin", "/bin.perdu/sh", "POSIX", "/bin/sh")
essai("rescue : commande de disques", "/rescue/mknod 2>&1; echo r=$?", "usage")

essai("dtrace -l : les sondes", "dtrace -l | grep -c 'syscall::open:'", "2")
essai("dtrace -c : comptes par programme", "dtrace -c 'cat /etc/motd >/dev/null; ls / >/dev/null'", "PROGRAMME", "cat", "ls", "open")
essai("dtrace -n et -x : une seule sonde, un seul programme",
      "dtrace -n syscall::open:return -x cat -c 'ls / >/dev/null; cat /nexiste 2>/dev/null; true' >/tmp/d; cat /tmp/d; grep -c '^ls ' /tmp/d; grep -c '^cat  *open  *return' /tmp/d",
      "0\n1\n")
essai("dtrace -F : chaque evenement, avec l'erreur", "dtrace -F -n syscall::open:return -x cat -c 'cat /nexiste 2>/dev/null; true'", "open:return erreur 2")
essai("dtrace : code de la commande", "dtrace -c 'exit 3' >/dev/null", code=3)
essai("dtrace -p : un processus deja lance",
      "sh -c 'while :; do sleep 1; done' & p=$!; dtrace -p $p -t 3; kill $p", "sleep", "PROGRAMME", delai=60)
essai("dtrace : sonde inconnue", "dtrace -n syscall::nexiste:entry -c true", "sonde inconnue", code=1)
essai("dtrace : processus inconnu", "dtrace -p 9999 -t 1", "ktrace", code=1)
essai("dtrace : releves retires de /tmp", "ls /tmp | grep -c dtrace", "0", code=1)
