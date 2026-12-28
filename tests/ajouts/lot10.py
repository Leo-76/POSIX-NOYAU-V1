# lot 10 : mkfs, mount, umount, verifications, dump et restor
_d = os.path.join(_tmp, "ide.img")
with open(_d, "wb") as _f:
    _f.truncate(8 << 20)
_dm = Machine(iso, ["-drive", "file=%s,format=raw,if=ide" % _d])
verifie("disques : la machine demarre avec un disque IDE", _dm.demarre(60))


def _e(nom, commande, *attendus, code=0, delai=60):
    sortie, rendu = _dm.lance(commande, delai)
    verifie(nom, rendu == code and all(a in sortie for a in attendus), "%d %s" % (rendu, sortie))


_e("mkfs : une image dans un fichier", "mkfs /tmp/img 64", "64 blocs")
_e("mkfs : refuse d'ecraser", "mkfs /tmp/img 64", "deja", code=2)
_e("icheck : image neuve", "icheck /tmp/img", "1 inodes", "0 marques libres a tort, 0 perdus")
_e("dcheck : image neuve", "dcheck /tmp/img", "0 defaut")
_e("icheck : pas un systeme de fichiers", "echo abc >/tmp/nul; icheck /tmp/nul", "icheck:", code=2)
_e("mount : ecrit des fichiers", "mkdir /disque/a && echo bonjour >/disque/a/f && ln /disque/a/f /disque/g && ls /disque/a", "f")
_e("mkfs : refuse le disque monte", "mkfs -f /dev/disque", "mkfs:", code=2)
_e("umount : occupe", "cd /disque/a && umount", "umount:", code=1)
_e("umount", "cd / && umount && ls /disque && echo vide", "vide")
_e("disque : icheck apres usage", "icheck /dev/disque", "0 marques libres a tort, 0 perdus")
_e("disque : dcheck apres usage", "dcheck /dev/disque", "0 defaut")
_e("disque : ncheck", "ncheck /dev/disque", "/a/f", "/g", "/a/")
_e("mount : les fichiers sont revenus", "mount && cat /disque/g && umount", "bonjour")
_e("mkfs : le disque demonte", "mkfs -f /dev/disque && mount && ls -a /disque && echo neuf >/disque/n && cat /disque/n && umount", "inodes", "neuf")
_e("disque : mkfs est lu par le noyau sans defaut", "icheck /dev/disque && dcheck /dev/disque", "0 perdus", "0 defaut")
_s, _r = _dm.lance("ncheck /dev/disque | grep /n", 30)
_no = _s.split()[0] if _s.split() else "0"
_e("clri puis dcheck voit le defaut", "clri /dev/disque %s && dcheck /dev/disque" % _no, "designe l'inode libre", code=1)
_e("icheck -s recupere les blocs", "icheck -s /dev/disque; icheck /dev/disque", "carte refaite", "0 marques libres a tort, 0 perdus")
_e("mknod : tube", "mknod /tmp/tube p && (echo par-le-tube >/tmp/tube &) && cat /tmp/tube", "par-le-tube")
_e("mknod : usage", "mknod /tmp/x", "usage", code=2)
_e("dump : niveau 0", "cd /tmp && mkdir -p s/d r && echo un >s/d/a && echo deux >s/b && sleep 2 && dump -0 -u z0 s && restor t z0; cd /",
   "niveau 0 : 2 fichier(s)", "d/a")
_e("dump : niveau 1 ne prend que les changements", "cd /tmp && sleep 2 && echo trois >s/c && dump -1 z1 s && restor t z1; cd /",
   "niveau 1 : 1 fichier(s)", "c")
_e("restor : tout revient", "cd /tmp/r && restor x ../z0 && restor x ../z1 && cat d/a b c; cd /", "un", "deux", "trois")
_e("restor : un seul fichier", "mkdir /tmp/r2 && cd /tmp/r2 && restor x ../z0 d && ls -R . ; cd /", "a")
_e("restor : chemin qui sort refuse", "cd /tmp/r2 && printf 'OSPDUMP1 0 0\\nf 644 0 0 1 0 ../x\\nyfin\\n' >m && restor x m; cd /", "refuse")
_dm.arrete()
