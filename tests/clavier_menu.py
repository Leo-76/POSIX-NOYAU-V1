#!/usr/bin/env python3
"""Regression : apres avoir valide le menu par Entree, le clavier PS/2 doit repondre (ISO, QEMU)."""
import os, subprocess, sys, tempfile, time
racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
journal = os.path.join(tempfile.mkdtemp(), "serie.log")
q = subprocess.Popen(["qemu-system-x86_64", "-cdrom", os.path.join(racine, "build/posix-noyau.iso"), "-m", "128",
                      "-display", "none", "-serial", "file:" + journal, "-monitor", "stdio"],
                     stdin=subprocess.PIPE, stdout=subprocess.DEVNULL)

def moniteur(c, pause=0.15):
    q.stdin.write((c + "\n").encode()); q.stdin.flush(); time.sleep(pause)

time.sleep(6)
moniteur("sendkey ret", 3)
for touche in ["e", "c", "h", "o", "spc", "o", "k", "ret"]:
    moniteur("sendkey " + touche)
time.sleep(1); moniteur("quit"); q.wait()
bon = b"\nok" in open(journal, "rb").read().replace(b"\r", b"")
print("OK   " if bon else "ECHEC", "clavier apres le menu")
sys.exit(0 if bon else 1)
