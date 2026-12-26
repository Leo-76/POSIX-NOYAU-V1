#!/usr/bin/env python3
"""Demarre sans port serie (comme Parallels) : l'ecran doit garder le message d'accueil et l'invite."""
import os, subprocess, sys, tempfile, time

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
image = sys.argv[1] if len(sys.argv) > 1 else os.path.join(racine, "build", "noyau.elf")
boot = ["-cdrom", image] if image.endswith(".iso") else ["-kernel", image]
with tempfile.TemporaryDirectory() as d:
    ppm = os.path.join(d, "ecran.ppm")
    q = subprocess.Popen(["qemu-system-x86_64", "-m", "128", *boot, "-serial", "none", "-display", "none",
                          "-monitor", "stdio"], stdin=subprocess.PIPE, stdout=subprocess.DEVNULL)
    try:
        time.sleep(10)
        q.stdin.write(f"screendump {ppm}\n".encode()); q.stdin.flush(); time.sleep(1)
        with open(ppm, "rb") as f:
            f.readline(); largeur, hauteur = map(int, f.readline().split()); f.readline(); points = f.read()
    finally:
        q.kill()
clairs = sum(1 for i in range(0, len(points), 3) if points[i] > 100)
bon = clairs > 500      # un ecran efface ne garde que le curseur, moins de 30 points
print("OK    " if bon else "ECHEC ", f"demarrage sans port serie ({clairs} points allumes)")
sys.exit(0 if bon else 1)
