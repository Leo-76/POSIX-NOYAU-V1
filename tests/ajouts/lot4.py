# lot 4 : pilotes. Le materiel et les fichiers images sont prepares par hote.py

essai("/dev/pci liste les appareils", "cat /dev/pci", "8086:100e 020000", "8086:2415 040100", " 010601")
essai("SATA : annonce et noeud", "ls -l /dev/sata", "crw-------")
essai("SATA : lit ce que l'hote a ecrit", "dd if=/dev/sata bs=512 count=1 2>/dev/null | head -n 1", "ecrit par l'hote")
essai("SATA : ecrit au milieu", "echo -n 'ecrit par le noyau' | dd of=/dev/sata bs=1000 seek=5 conv=notrunc")
essai("SATA : relit", "dd if=/dev/sata bs=1000 skip=5 count=1 2>/dev/null >/tmp/s; grep -c 'par le noyau' /tmp/s", "1")
essai("SATA : gros transfert aller et retour",
      "cat /bin/sh >/tmp/g; dd if=/tmp/g of=/dev/sata bs=4096 seek=256 conv=notrunc 2>/dev/null; "
      "dd if=/dev/sata bs=4096 skip=256 count=64 2>/dev/null | cmp - /tmp/g", "fin de /tmp/g atteinte", code=1, delai=90)
essai("SATA : rien apres la fin", "dd if=/dev/sata bs=1048576 skip=8 count=1 | wc -c", "0")
with open(_disque, "rb") as _f:
    _image = _f.read()
verifie("SATA : l'hote voit l'ecriture, et le reste est intact",
        _image[5000:5018] == b"ecrit par le noyau" and _image[:16] == b"ecrit par l'hote" and _image[4990:5000] == b"\0" * 10
        and _image[5018:5030] == b"\0" * 12)

essai("ping la passerelle", "ping -c 2 10.0.2.2", "2 envoyes, 2 recus")
essai("ping une adresse sans machine", "ping -c 1 10.0.2.99", "pas de reponse ARP", code=1)
essai("ping : usage", "ping 1.2.3", "usage", code=2)
essai("reseau : trame trop courte refusee", "echo x >/dev/reseau || echo refuse", "refuse")

essai("bip", "bip 1000 500", delai=60)
essai("bip : usage", "bip 5", "usage", code=2)
essai("son : taille impaire refusee", "echo x >/dev/son || echo refuse", "refuse")

# clavier : on charge l'allemand, puis on frappe la touche physique "y" sur le clavier PS/2 de QEMU
essai("kbdmap -c de", "kbdmap -c de")
_recu = touches("read k; echo lu=$k", ["y", "z", "ret"])
verifie("clavier charge : y et z echanges", "lu=zy" in _recu, _recu)
essai("kbdmap -c us", "kbdmap -c us")
_recu = touches("read k; echo lu=$k", ["y", "z", "ret"])
verifie("clavier charge : retour a us", "lu=yz" in _recu, _recu)
essai("clavier : table incomplete refusee", "echo abc >/dev/clavier || echo refuse", "refuse")
