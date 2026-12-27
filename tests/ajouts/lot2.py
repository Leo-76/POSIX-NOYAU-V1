# lot 2 : les outils de tools/, essayes sur la machine qui construit
import tempfile

_r = outil("verifie_depot.py")
verifie("verifie_depot : le depot passe", _r.returncode == 0, _r.stdout)
with tempfile.TemporaryDirectory() as _d:
    subprocess.run(["git", "init", "-q", _d], check=True)
    open(os.path.join(_d, "vide.c"), "w").close()
    with open(os.path.join(_d, "a.md"), "w") as _f:
        _f.write("ecrire a quelqu.un" + "@" + "domaine-test.fr\nsysteme " + "certifie\nnon certifie\n")
    subprocess.run(["git", "-C", _d, "add", "-A"], check=True)
    _r = outil("verifie_depot.py", _d)
    verifie("verifie_depot : trouve vide, adresse et affirmation",
            _r.returncode == 1 and all(x in _r.stdout for x in ("vide.c:0", "a.md:1: adresse", "a.md:2: affirmation", "3 faute")), _r.stdout)

_noyau64 = os.path.join(racine, "build/noyau64.elf")
_a = [l.split() for l in subprocess.run(["nm", _noyau64], capture_output=True, text=True).stdout.splitlines()]
_a = next(int(l[0], 16) for l in _a if len(l) == 3 and l[2] == "kmain")
_r = outil("symbolise.py", "%x" % (_a + 16))
verifie("symbolise : kmain+0x10", _r.returncode == 0 and "kmain+0x10" in _r.stdout, _r.stdout + _r.stderr)
verifie("symbolise : adresse hors du code", outil("symbolise.py", "1").returncode == 1)

_r = outil("tailles.py")
verifie("tailles", _r.returncode == 0 and " sh\n" in _r.stdout and "noyau.elf" in _r.stdout, _r.stdout + _r.stderr)

_r = outil("qemu_sh.py", "echo essai-$((6*7))", "uname", timeout=120)
verifie("qemu_sh : deux commandes", _r.returncode == 0 and "essai-42" in _r.stdout and "POSIX" in _r.stdout, _r.stdout + _r.stderr)
verifie("qemu_sh : code d'echec rendu", outil("qemu_sh.py", "false", timeout=120).returncode == 1)
