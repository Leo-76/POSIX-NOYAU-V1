# secure

`chiffre` chiffre et dechiffre un fichier avec les primitives de `crypto/` (voir son README) :
outil pedagogique, **non audite**.

Construire : `make` a la racine, ou `make -C secure/chiffre`.

    chiffre -c secret.txt secret.chf
    chiffre -d secret.chf clair.txt

Le sel et le nonce viennent de `getentropy` : `RDRAND` quand le processeur l'a, sinon un repli noyau
(`sys/crypto/entropie.c`) qui refuse de servir avant d'avoir vu assez d'entrées. Ce repli est **plus faible
qu'un générateur matériel et non audité**.
