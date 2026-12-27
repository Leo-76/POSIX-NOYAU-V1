#!/usr/bin/env python3
"""Essais des ajouts (manuel, donnees de share/, outils, bibliotheques, pilotes), dans le noyau sous QEMU.
Usage : python3 tests/ajouts.py [--iso build/posix-noyau.iso]"""
import os, re, select, subprocess, sys, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
base = ["qemu-system-x86_64", "-m", "128", "-display", "none", "-serial", "stdio", "-monitor", "none", "-no-reboot"]
if "--iso" in sys.argv:
    cible = ["-cdrom", sys.argv[sys.argv.index("--iso") + 1], "-boot", "d"]
else:
    cible = ["-kernel", os.path.join(racine, "build/noyau.elf")]
q = subprocess.Popen(base + cible, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
journal = b""
total = reussis = numero = 0


def attend(motif, delai):
    global journal
    fin = time.time() + delai
    while time.time() < fin:
        if motif in journal.replace(b"\r", b""):
            return True
        if select.select([q.stdout], [], [], 0.05)[0]:
            d = os.read(q.stdout.fileno(), 4096)
            if not d:
                break
            journal += d
    return False


def lance(commande, delai=30):
    """Tape la commande dans le shell ; rend (ce qu'elle a ecrit, son code)."""
    global journal, numero
    numero += 1
    journal = b""
    # le marqueur contient un calcul : la ligne renvoyee par le terminal ne le contient pas
    for c in ("%s; echo \"<$((%d+0)):$?>\"\n" % (commande, numero)).encode():
        q.stdin.write(bytes([c]))
        q.stdin.flush()
        time.sleep(0.003)
    if not attend(b"<%d:" % numero, delai):
        return "", -1
    attend(b"# ", 5)
    texte = journal.replace(b"\r", b"").decode("latin-1")
    texte = texte[texte.index("\n") + 1:]
    m = re.search(r"<%d:(\d+)>" % numero, texte)
    return texte[:m.start()], int(m.group(1))


def verifie(nom, bon, detail=""):
    global total, reussis
    total += 1
    reussis += bool(bon)
    print("OK   " if bon else "ECHEC", nom)
    if not bon and detail:
        print("     ", repr(detail[-600:]))


def essai(nom, commande, *attendus, code=0, delai=30):
    sortie, rendu = lance(commande, delai)
    verifie(nom, rendu == code and all(a in sortie for a in attendus), "%d %s" % (rendu, sortie))


exec(open(os.path.join(racine, "tests/ajouts/hote.py")).read())
if not attend(b"# ", 40):
    print("ECHEC demarrage")
    sys.exit(1)
for lot in sorted(os.listdir(os.path.join(racine, "tests/ajouts"))):
    if lot.startswith("lot"):
        exec(open(os.path.join(racine, "tests/ajouts", lot)).read())
q.kill()
print("ajouts : %d/%d" % (reussis, total))
sys.exit(0 if reussis == total else 1)
