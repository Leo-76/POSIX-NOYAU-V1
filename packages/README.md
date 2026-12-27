# packages

`paquet`, un petit outil de paquets propre a ce systeme.

    paquet creer nom dossier archive.pqt
    paquet [-r racine] installer archive.pqt
    paquet [-r racine] lister [nom]
    paquet [-r racine] retirer nom

Les chemins absolus, les composants `..` et les dossiers qui sont des liens sont refuses ; rien n'est
ecrase ; les bits set-uid ne sont pas repris. Ni signature, ni dependances, ni scripts.
