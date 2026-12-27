#!/usr/bin/env python3
"""Retrouve la fonction qui contient une adresse, par exemple le rip d'une faute du noyau.
Usage : symbolise.py [-e programme.elf] adresse... (noyau par defaut ; adresses en hexadecimal)"""
import bisect, os, subprocess, sys

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def symboles(elf):
    """Les symboles de code, tries par adresse."""
    sortie = subprocess.run(["nm", "-n", "--defined-only", elf], capture_output=True, text=True, check=True).stdout
    return [(int(a, 16), nom) for a, genre, nom in (l.split(maxsplit=2) for l in sortie.splitlines()) if genre in "tTwW"]


def cherche(table, adresse):
    i = bisect.bisect_right([a for a, _ in table], adresse) - 1
    if i < 0:
        return None
    debut, nom = table[i]
    return "%s+0x%x" % (nom, adresse - debut)


def main(args):
    elf = os.path.join(RACINE, "build/noyau64.elf")
    if args[:1] == ["-e"] and len(args) > 1:
        elf, args = args[1], args[2:]
    if not args:
        print(__doc__, file=sys.stderr)
        return 2
    table = symboles(elf)
    if not table:
        print("symbolise: %s n'a pas de table de symboles" % elf, file=sys.stderr)
        return 1
    rendu = 0
    for a in args:
        try:
            trouve = cherche(table, int(a, 16))
        except ValueError:
            trouve = None
        print(a, trouve or "?")
        rendu |= not trouve
    return rendu


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
