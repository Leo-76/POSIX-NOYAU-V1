# un disque NVMe (sys/dev/nvme.c), en lecture seule : l'image doit rester identique
_img = tempfile.mktemp()
_contenu = bytearray(8 << 20)
_contenu[:12] = b"debut-nvme\n\n"
_contenu[1000000:1000010] = b"milieu-ok\n"
_contenu[-9:] = b"fin-nvme\n"
open(_img, "wb").write(_contenu)
_nvme = Machine(iso, ["-drive", "file=%s,format=raw,if=none,id=n0" % _img, "-device", "nvme,serial=essai,drive=n0"])
verifie("NVMe : demarrage", _nvme.demarre(60))
_sortie, _code = _nvme.lance("head -n 1 /dev/nvme")
verifie("NVMe : le premier bloc est lu", "debut-nvme" in _sortie, _sortie)
_sortie, _code = _nvme.lance("dd if=/dev/nvme bs=1000 skip=1000 count=1 2>/dev/null | head -n 1")
verifie("NVMe : une lecture a une position quelconque", "milieu-ok" in _sortie, _sortie)
_sortie, _code = _nvme.lance("tail -c 9 /dev/nvme", 60)
verifie("NVMe : la fin du disque", "fin-nvme" in _sortie, _sortie)
_sortie, _code = _nvme.lance("echo ecrase >/dev/nvme")
verifie("NVMe : l'ecriture est refusee, meme a root", _code != 0, _sortie)
_nvme.arrete()
verifie("NVMe : l'image n'a pas change", open(_img, "rb").read() == bytes(_contenu))
os.remove(_img)
