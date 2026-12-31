#!/usr/bin/env python3
"""zlib (contrib/zlib) sur la libc de V1 : son programme d'essai, lance dans le noyau sous QEMU.
Le programme est donne a la machine comme disque brut, lu sur /dev/disque. Usage : python3 tests/contrib_zlib.py"""
import os, subprocess, sys, tempfile

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(racine, "tools"))
from qemu_sh import Machine

subprocess.run(["make", "-C", os.path.join(racine, "contrib/zlib")], check=True, capture_output=True)
programme = open(os.path.join(racine, "build/contrib/zlib/example"), "rb").read()
image = tempfile.mktemp()
with open(image, "wb") as f:
    f.write(programme.ljust((len(programme) // 1048576 + 1) * 1048576, b"\0"))
machine = Machine(None, ["-drive", "file=%s,format=raw,if=ide" % image])
bon, sortie = False, "ECHEC demarrage"
if machine.demarre():
    sortie, code = machine.lance("cd /tmp && head -c %d /dev/disque >example && chmod 755 example && ./example" % len(programme), 60)
    bon = code == 0 and "uncompress(): hello, hello!" in sortie and "inflate with dictionary" in sortie
machine.arrete()
os.remove(image)
print(sortie)
print("zlib :", "OK" if bon else "ECHEC")
sys.exit(not bon)
