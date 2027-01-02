# une cle USB (sys/dev/usb_stockage) : branchee a la machine, puis derriere un concentrateur
for _ou, _periph in (("au port", ["-device", "usb-storage,bus=x.0,drive=c"]),
                     ("derriere un concentrateur", ["-device", "usb-hub,bus=x.0,port=1", "-device", "usb-storage,bus=x.0,port=1.1,drive=c"]),
                     ("sur un second controleur", ["-device", "usb-kbd,bus=x.0", "-device", "qemu-xhci,id=y",
                                                   "-device", "usb-storage,bus=y.0,drive=c"])):
    _img = tempfile.mktemp()
    with open(_img, "wb") as _f:
        _f.write(b"ecrit par l'hote\n")
        _f.truncate(8 << 20)
    _cm = Machine(iso, ["-device", "qemu-xhci,id=x", "-drive", "id=c,if=none,format=raw,file=" + _img] + _periph)
    verifie("cle %s : la machine demarre" % _ou, _cm.demarre(60))

    def _c(nom, commande, attendu, code=0):
        sortie, rendu = _cm.lance(commande, 90)
        verifie("cle %s : %s" % (_ou, nom), rendu == code and attendu in sortie, "%d %s" % (rendu, sortie))

    _c("listee", "cat /dev/usb", "stockage")
    _c("noeud", "ls -l /dev/cle", "crw-------")
    _c("lit", "head -n 1 /dev/cle", "ecrit par l'hote")
    _c("ecrit au milieu", "echo -n 'ecrit par le noyau' | dd of=/dev/cle bs=1000 seek=5 conv=notrunc 2>/dev/null; echo fait", "fait")
    _c("relit", "dd if=/dev/cle bs=1000 skip=5 count=1 2>/dev/null >/tmp/s; grep -c 'par le noyau' /tmp/s", "1")
    _c("gros aller et retour", "cat /bin/sh >/tmp/g; dd if=/tmp/g of=/dev/cle bs=4096 seek=256 conv=notrunc 2>/dev/null; "
       "dd if=/dev/cle bs=4096 skip=256 count=64 2>/dev/null | cmp - /tmp/g", "fin de /tmp/g atteinte", code=1)
    _c("rien apres la fin", "dd if=/dev/cle bs=1048576 skip=8 count=1 2>/dev/null | wc -c", "0")
    _cm.arrete()
    with open(_img, "rb") as _f:
        _vu = _f.read()
    verifie("cle %s : l'hote voit l'ecriture" % _ou, _vu[5000:5018] == b"ecrit par le noyau" and _vu[:16] == b"ecrit par l'hote")
    os.unlink(_img)
