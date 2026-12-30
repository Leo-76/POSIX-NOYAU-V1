#!/usr/bin/env python3
"""Ecran VGA et clavier PS/2 : on tape par le moniteur de QEMU et on relit la memoire de l'ecran.
Usage : python3 tests/ecran.py [build] ; laisse build/ecran.ppm, la capture de l'ecran."""
import os, socket, subprocess, sys, tempfile, time

B = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "build")
TOUCHES = {" ": "spc", "\n": "ret", "a": "q", "q": "a", "z": "w", "w": "z", "m": "semicolon", "-": "6"}
reussis, total = 0, 0

def verifie(nom, ok):
    global reussis, total
    total += 1
    reussis += bool(ok)
    print("  %s %s" % ("OK   " if ok else "ECHEC", nom))

rep = tempfile.mkdtemp()
q = subprocess.Popen(["qemu-system-x86_64", "-m", "256", "-display", "none", "-serial", "null", "-no-reboot",
                      "-kernel", os.path.join(B, "noyau.elf"), "-monitor", "unix:%s/mon,server,nowait" % rep],
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
s = socket.socket(socket.AF_UNIX)

def moniteur(commande):
    s.sendall((commande + "\n").encode())
    recu = b""
    while not recu.endswith(b"(qemu) "):
        recu += s.recv(4096)

def ecran():
    f = os.path.join(rep, "vga")
    moniteur('pmemsave 0xb8000 4000 "%s"' % f)
    d = open(f, "rb").read()
    return "\n".join(d[i:i + 160:2].decode("cp437").rstrip() for i in range(0, 4000, 160))

def attend(condition, delai=20):
    fin = time.time() + delai
    while time.time() < fin:
        if condition(ecran()):
            return True
        time.sleep(0.3)
    return False

def tape(texte):
    for c in texte:
        moniteur("sendkey " + TOUCHES.get(c, c))
        time.sleep(0.05)

try:
    for _ in range(100):
        try:
            s.connect(rep + "/mon")
            break
        except OSError:
            time.sleep(0.1)
    while not s.recv(4096).endswith(b"(qemu) "):
        pass
    print("ecran et clavier")
    verifie("invite a l'ecran", attend(lambda e: "essai$" in e))
    tape("uname\n")
    verifie("uname tape au clavier AZERTY", attend(lambda e: "sys/hybride x86_64" in e))
    tape("echo azqwm\n")
    verifie("lettres AZERTY", attend(lambda e: "\nazqwm\n" in e))
    tape("clear\n")
    verifie("clear vide l'ecran", attend(lambda e: e.strip() == "essai$"))
    tape("dmesg\n")
    verifie("dmesg montre le demarrage", attend(lambda e: "memoire :" in e and "horloge" in e))
    moniteur('screendump "%s"' % os.path.join(B, "ecran.ppm"))
finally:
    q.kill()
    q.wait()
print("%d/%d" % (reussis, total))
sys.exit(reussis != total)
