# lot 14 : cu (second port serie), uucp et learn
def _correspondant():
    """La machine d'en face : repond sur le second port serie de QEMU."""
    s = socket.socket(socket.AF_UNIX)
    s.connect(_serie2)
    s.settimeout(20)
    recu = b""
    while b"salut\n" not in recu:
        d = s.recv(64)
        if not d:
            break
        recu += d
    s.sendall(b"reponse du correspondant\n")
    time.sleep(3)
    s.close()
    _recu.append(recu)


_recu = []
_fil = threading.Thread(target=_correspondant, daemon=True)
_fil.start()
essai("cu : envoie et recoit", "(sleep 1; echo salut; sleep 2; echo '~.') | cu", "reponse du correspondant", "Deconnecte", delai=40)
_fil.join(10)
verifie("cu : le correspondant a recu la ligne, pas le ~.", _recu == [b"salut\n"], repr(_recu))
essai("cu : ligne absente", "cu -l /dev/nulle", "/dev/nulle", code=1)
essai("uucpd : demarre", "uucpd -p 5540 /tmp/pub & sleep 1; echo lance", "lance")
essai("uucp : envoi puis retour", "echo contenu secret >/tmp/a && uucp -p 5540 /tmp/a 127.0.0.1:copie && cat /tmp/pub/copie && "
      "uucp -p 5540 127.0.0.1:copie /tmp/b && cmp /tmp/a /tmp/b && echo pareil", "contenu secret", "pareil", delai=60)
essai("uucp : n'ecrase pas", "uucp -p 5540 /tmp/a 127.0.0.1:copie", "uucp:", code=1)
essai("uucp : hors du dossier refuse", "uucp -p 5540 127.0.0.1:../a /tmp/c", "indisponible", code=1)
essai("uucp : envoi hors du dossier refuse", "uucp -p 5540 /tmp/a 127.0.0.1:/tmp/d; test ! -e /tmp/d && echo refuse", "refuse")
essai("uucp : lien refuse", "ln -s /etc/passwd /tmp/pub/l && uucp -p 5540 127.0.0.1:l /tmp/c", "indisponible", code=1)
essai("uucp : usage", "uucp a b", "usage", code=2)
essai("uucpd : arret", "kill %1; sleep 1; echo fini", "fini")
essai("learn : sujets", "learn", "fichiers", "tubes")
essai("learn : une lecon reussie", "printf 'pret\\necho bonjour >salut\\npret\\nfin\\n' | learn fichiers", "Pas encore", "Juste.", "lecon 2", delai=60)
essai("learn : toutes les lecons de tubes", "printf 'grep -c pomme liste >nombre\\npret\\nsort liste | uniq >unique\\npret\\necho lundi >>agenda\\npret\\n' | learn tubes",
      "lecon 3", "Fin des lecons sur tubes", delai=90)
essai("learn : lecons de fichiers", "printf 'cp notes copie\\npret\\nmv brouillon lettre\\npret\\nmkdir archives\\ncp notes archives/\\npret\\nrm vieux\\npret\\n' | learn fichiers 2",
      "Fin des lecons sur fichiers", delai=90)
essai("learn : sujet inconnu", "learn rien", "pas de lecon", code=1)
