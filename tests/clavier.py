#!/usr/bin/env python3
"""Demarre l'ISO, tape au clavier PS/2 (AZERTY) et capture l'ecran VGA dans captures/*.png."""
import os, re, struct, subprocess, sys, tempfile, time, zlib

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
serie = tempfile.NamedTemporaryFile(delete=False).name
q = subprocess.Popen(["qemu-system-x86_64", "-m", "128", "-display", "none", "-no-reboot", "-boot", "d",
                      "-cdrom", os.path.join(racine, "build/posix-noyau.iso"),
                      "-serial", "file:" + serie, "-monitor", "stdio"],
                     stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, text=True)


def moniteur(c, pause=0.06):
    q.stdin.write(c + "\n")
    q.stdin.flush()
    time.sleep(pause)


def attend(motif, delai=60):
    fin = time.time() + delai
    while time.time() < fin:
        texte = open(serie, "rb").read().replace(b"\r", b"")
        if (re.search(motif, texte) if isinstance(motif, re.Pattern) else motif in texte):
            return True
        time.sleep(0.2)
    return False


# position des touches sur un clavier francais (noms QEMU = disposition US)
TOUCHES = {" ": "spc", "\n": "ret", "a": "q", "q": "a", "z": "w", "w": "z", "m": "semicolon", "/": "shift-dot",
           "|": "alt_r-6", "-": "6", ".": "shift-comma", ";": "comma", "*": "backslash"}


def tape(s):
    for c in s:
        moniteur("sendkey " + TOUCHES.get(c, c))


def capture(nom):
    ppm = serie + ".ppm"
    moniteur("screendump " + ppm, 1.0)
    d = open(ppm, "rb").read()
    _, taille, _, pixels = d.split(b"\n", 3)
    l, h = map(int, taille.split())
    brut = b"".join(b"\0" + pixels[y * l * 3:(y + 1) * l * 3] for y in range(h))

    def bloc(t, x):
        return struct.pack(">I", len(x)) + t + x + struct.pack(">I", zlib.crc32(t + x))
    os.makedirs(os.path.join(racine, "captures"), exist_ok=True)
    open(os.path.join(racine, "captures", nom), "wb").write(
        b"\x89PNG\r\n\x1a\n" + bloc(b"IHDR", struct.pack(">IIBBBBB", l, h, 8, 2, 0, 0, 0)) + bloc(b"IDAT", zlib.compress(brut, 9)) + bloc(b"IEND", b""))
    os.remove(ppm)


ok = []
try:
    ok.append(("demarrage de l'ISO", attend(b"OSPX# ")))
    for commande in ("uname\n", "ls -l /\n", "echo azerty ; ls /etc/m* | wc\n"):
        tape(commande)
        time.sleep(2)          # ne pas taper pendant que la commande ecrit
    ok.append(("saisie AZERTY avec / - * | ;", attend(b"azerty\n1 1 10\n")))
    capture("osp-shell.png")
    tape("essais\n")
    ok.append(("essais lances au clavier", attend(re.compile(rb"BILAN (\d+)/\1\b"), 180)))
    capture("osp-essais.png")
finally:
    q.kill()
    os.remove(serie)
for nom, r in ok:
    print(("OK    " if r else "ECHEC ") + nom)
sys.exit(0 if ok and all(r for _, r in ok) else 1)
