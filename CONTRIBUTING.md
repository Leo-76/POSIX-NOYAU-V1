# Contribuer

## Regles

- Seulement du code ecrit pour ce systeme : rien repris d'un autre systeme ou d'une autre bibliotheque.
- Ne recopier ni le texte ni les exemples des normes ; ne pas presenter V1 comme certifie.
- Pas de fichier vide ; une commande, une bibliotheque, un element par fichier.
- Dire clairement ce que le noyau ou une commande ne sait pas faire.

## Construire et essayer

    make
    make test
    python3 tests/shell.py
    python3 tests/securite.py          # et avec --max
    make iso

Une correction vient avec son essai. La posixtestsuite n'est pas dans le depot
(voir tests/pts/compiler.py pour la lancer sur une copie a part).
