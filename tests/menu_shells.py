#!/usr/bin/env python3
"""Les entrees « sh » et « psh » du menu de l'ISO : la console obtient bien ce shell, avec
l'invite « OSPX# » (QEMU).
Usage : python3 tests/menu_shells.py (apres make iso)"""
import os, sys, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(racine, "tools"))
from qemu_sh import Machine

reussis = 0
for touche, shell in (("1", "sh"), ("2", "psh")):
    m = Machine(os.path.join(racine, "build/posix-noyau.iso"))
    time.sleep(6)                                   # le temps que le menu s'affiche
    m.tape(touche + "\r")
    sortie = ""
    if m.demarre(60):
        sortie, _ = m.lance("cat /proc/$$/comm 2>/dev/null || ps -p $$")
    bon = shell in sortie.split() and b"OSPX# " in m.journal
    reussis += bon
    print("OK   " if bon else "ECHEC", "menu : entree", touche, "donne", shell, "" if bon else repr(sortie))
    m.arrete()
print("menu_shells : %d/2" % reussis)
sys.exit(reussis != 2)
