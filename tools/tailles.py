#!/usr/bin/env python3
"""Taille du noyau et des programmes construits, des plus gros aux plus petits.
Usage : tailles.py [dossier_build]. Signale ce qui approche la limite de 2 Mo par fichier."""
import os, sys

LIMITE = 2 * 1024 * 1024


def mesures(build):
    b = os.path.join(build, "bin")
    return sorted(((os.path.getsize(os.path.join(b, n)), n) for n in os.listdir(b)), reverse=True)


def main(build):
    if not os.path.isdir(os.path.join(build, "bin")):
        print("tailles: rien de construit dans %s (faire make)" % build, file=sys.stderr)
        return 1
    liste = mesures(build)
    for taille, nom in liste:
        print("%9d  %s%s" % (taille, nom, "  <- plus de 80 % de la limite" if taille > LIMITE * 8 // 10 else ""))
    print("%9d  total de %d programmes" % (sum(t for t, _ in liste), len(liste)))
    noyau = os.path.join(build, "noyau.elf")
    if os.path.exists(noyau):
        print("%9d  noyau.elf, programmes et fichiers compris" % os.path.getsize(noyau))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build")))
