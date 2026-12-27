# secure

`chiffre` chiffre et dechiffre un fichier avec les primitives de `crypto/` (voir son README) :
outil pedagogique, **non audite**.

Construire : `make` a la racine, ou `make -C secure/chiffre`.

    chiffre -c secret.txt secret.chf
    chiffre -d secret.chf clair.txt

Le sel et le nonce viennent de `getentropy`, qui exige l'instruction RDRAND : sans elle (processeur
par defaut de QEMU) `chiffre -c` refuse. Essayer avec `-cpu max`.
