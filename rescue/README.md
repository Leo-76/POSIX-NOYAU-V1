# rescue

Commandes de secours, a la maniere de FreeBSD : un seul programme lie statiquement, `/rescue/rescue`, et un
lien par commande (`/rescue/sh`, `/rescue/ls`, `/rescue/mount`...). `rescue/rescue/Makefile` le construit a
partir des sources de `bin/sh`, `bin/boite` et `sbin/disques`, sans les copier ; le seul code propre est
l'aiguillage `rescue.c`.

Il sert quand `/bin` est abime ou deplace :

    /rescue/sh
    PATH=/rescue

Les programmes de V1 etaient deja lies statiquement : `/rescue` apporte une seconde copie, pas une autre
facon de lier. `vi`, `init` et les programmes set-uid n'y sont pas. Comme tout `/`, il est en memoire et
reconstruit au demarrage.
