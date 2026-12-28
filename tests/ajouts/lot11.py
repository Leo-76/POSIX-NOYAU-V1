# lot 11 : comptabilite, sessions et etat de la machine
essai("accton", "accton /var/log/pacct && echo un >/dev/null && ls / >/dev/null && ls / >/dev/null && sleep 1 && accton")
essai("sa : par commande", "sa", "commande", "sleep", "ls")
essai("sa : par utilisateur", "sa -u", "root")
essai("accton arrete : plus rien ne s'ajoute", "wc -c </var/log/pacct >/tmp/n1; ls / >/dev/null; wc -c </var/log/pacct >/tmp/n2; cmp /tmp/n1 /tmp/n2 && echo pareil", "pareil")
essai("accton : fichier absent", "accton /nulle/part", "/nulle/part", code=1)
# une session = un shell de la console, lance par init : le quitter la termine
essai("accton avant de quitter le shell", "accton /var/log/pacct")
machine.journal = b""
machine.tape("exit\n")
machine.attend(b"# ", 15)
time.sleep(1)
essai("last : la session du shell", "accton; last", "root", "sh")
essai("ac : le temps de la session", "ac -p", "root", "total")
essai("last : usage", "last -z", "usage", code=2)
essai("pstat", "pstat", "processus", "/ 64", "pages libres")
essai("iostat", "iostat 1 2", "repos%")
essai("iostat : usage", "iostat 0", "usage", code=2)
