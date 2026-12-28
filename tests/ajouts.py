#!/usr/bin/env python3
"""Essais des ajouts (manuel, donnees de share/, outils, bibliotheques, pilotes), dans le noyau sous QEMU.
Usage : python3 tests/ajouts.py [--iso build/posix-noyau.iso]"""
import os, re, socket, subprocess, sys, tempfile, threading, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(racine, "tools"))
from qemu_sh import Machine

iso = sys.argv[sys.argv.index("--iso") + 1] if "--iso" in sys.argv else None
options_qemu = []
total = reussis = 0


def verifie(nom, bon, detail=""):
    global total, reussis
    total += 1
    reussis += bool(bon)
    print("OK   " if bon else "ECHEC", nom, flush=True)
    if not bon and detail:
        print("     ", repr(detail[-600:]))


def essai(nom, commande, *attendus, code=0, delai=30):
    sortie, rendu = machine.lance(commande, delai)
    verifie(nom, rendu == code and all(a in sortie for a in attendus), "%d %s" % (rendu, sortie))


def _ecrit(chemin, texte):
    """Ecrit un fichier dans la machine, ligne par ligne (sans apostrophes)."""
    machine.lance("rm -f %s" % chemin)
    for ligne in texte.split("\n"):
        machine.lance("printf '%%s\\n' '%s' >>%s" % (ligne, chemin))


def outil(nom, *args, **kw):
    """Lance un outil de tools/ sur la machine qui construit."""
    return subprocess.run([sys.executable, os.path.join(racine, "tools", nom), *args], capture_output=True, text=True, **kw)


exec(open(os.path.join(racine, "tests/ajouts/hote.py")).read())
# COM2, pour cu : une prise locale que l'essai tient
_serie2 = os.path.join(tempfile.mkdtemp(prefix="serie2."), "com2")
options_qemu += ["-serial", "unix:%s,server=on,wait=off" % _serie2]
machine = Machine(iso, options_qemu)
if not machine.demarre():
    print("ECHEC demarrage")
    sys.exit(1)
for lot in sorted(os.listdir(os.path.join(racine, "tests/ajouts"))):
    if lot.startswith("lot"):
        exec(open(os.path.join(racine, "tests/ajouts", lot)).read())
machine.arrete()
# la sortie son n'est complete qu'apres l'arret : on y cherche le signal de bip
with open(_wav, "rb") as f:
    pcm = f.read()[44:]
forts = sum(abs(v) > 4000 for v in struct.unpack("<%dh" % (len(pcm) // 2), pcm[:len(pcm) // 2 * 2]))
verifie("bip : le signal arrive a la carte son", forts > 10000, "%d echantillons forts sur %d" % (forts, len(pcm) // 2))
print("ajouts : %d/%d" % (reussis, total))
sys.exit(0 if reussis == total else 1)
