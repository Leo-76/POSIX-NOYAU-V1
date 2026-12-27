# controles faits sur la machine qui construit, avant le demarrage


def _noyau(nom):
    texte = open(os.path.join(racine, "sys/dev/claviers.h")).read()
    return [int(x) for x in re.search(r"kb_%s\[0x59\] = \{([^}]*)\}" % nom, texte).group(1).split(",")]


def _fichier(nom):
    t = [[0] * 0x59 for _ in range(3)]
    for l in open(os.path.join(racine, "share/claviers/%s.kbd" % nom)):
        m = l.split()
        if len(m) == 4 and m[0].isdigit():
            for i in range(3):
                t[i][int(m[0])] = int(m[i + 1][1:]) if len(m[i + 1]) > 1 else ord(m[i + 1])
    return t


for _nom, _court in (("us", "us"), ("fr", "az")):
    verifie("clavier %s.kbd identique a la table du noyau" % _nom,
            _fichier(_nom) == [_noyau(_court + s) for s in ("_n", "_m", "_a")])


# materiel du lot 4 : disque AHCI de 8 Mo, carte son dont la sortie va dans un fichier, moniteur
import atexit, shutil, socket, struct, tempfile
_tmp = tempfile.mkdtemp(prefix="ajouts-")
atexit.register(shutil.rmtree, _tmp, True)
_disque, _wav, _moniteur = (os.path.join(_tmp, n) for n in ("sata.img", "son.wav", "moniteur"))
with open(_disque, "wb") as _f:
    _f.write(b"ecrit par l'hote\n")
    _f.truncate(8 << 20)
options_qemu += ["-device", "ahci,id=ahci", "-drive", "id=d0,if=none,format=raw,file=" + _disque,
                 "-device", "ide-hd,drive=d0,bus=ahci.0",
                 "-nic", "user,model=e1000",
                 "-audiodev", "wav,id=son,path=" + _wav, "-device", "AC97,audiodev=son",
                 "-monitor", "unix:%s,server,nowait" % _moniteur]


def touches(commande, noms):
    """Lance une commande qui lit une ligne, puis frappe sur le clavier PS/2 par le moniteur de QEMU."""
    machine.journal = b""
    machine.tape(commande + "\n")
    time.sleep(1)
    with socket.socket(socket.AF_UNIX) as s:
        s.connect(_moniteur)
        for n in noms:
            s.sendall(("sendkey %s\n" % n).encode())
            time.sleep(0.3)
    machine.attend(b"lu=", 10)
    machine.attend(b"# ", 5)
    return machine.journal.replace(b"\r", b"").decode("latin-1")
