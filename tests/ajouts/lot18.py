# lot 18 : libcalendar, libfetch et leurs commandes
essai("ncal : un mois", "ncal -w 12 2026", "decembre 2026", "ma  1  8 15 22 29", "49 50 51 52 53")
essai("ncal : Paques", "ncal -e 2027", "28/03/2027")
essai("fetch : reponse 200", "printf \"HTTP/1.0 200 OK\\r\\nContent-Length: 8\\r\\n\\r\\nbonjour\\n\" | nc -l 8181 >/dev/null & sleep 1; fetch -q -o - http://127.0.0.1:8181/x", "bonjour")
essai("fetch : erreur 404", "printf \"HTTP/1.0 404 Non\\r\\n\\r\\n\" | nc -l 8182 >/dev/null & sleep 1; fetch http://127.0.0.1:8182/x", "statut HTTP 404", code=1)
essai("fetch : https refuse", "fetch https://example.com/", "seul http://", code=1)
essai("whois : serveur local", "echo fiche-essai | nc -l 4343 >/tmp/wq & sleep 1; whois -h 127.0.0.1 -p 4343 nom-demande; sleep 1; cat /tmp/wq", "fiche-essai", "nom-demande")
essai("share/misc", "grep ESC /usr/share/misc/ascii", "27  1b")
