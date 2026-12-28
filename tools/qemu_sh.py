#!/usr/bin/env python3
"""Demarre le noyau sous QEMU et tape des commandes dans son shell, par la liaison serie.
Usage : qemu_sh.py [--iso image.iso] [--qemu "options"] commande...
Ecrit la sortie de chaque commande ; rend le code de la derniere qui echoue, ou 0.
Sert aussi de module (classe Machine) aux essais."""
import os, re, select, shlex, subprocess, sys, time

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class Machine:
    def __init__(self, iso=None, options=()):
        cible = ["-cdrom", iso, "-boot", "d"] if iso else ["-kernel", os.path.join(RACINE, "build/noyau.elf")]
        cmd = ["qemu-system-x86_64", "-m", "128", "-display", "none", "-serial", "stdio",
               *([] if "-monitor" in options else ["-monitor", "none"]), "-no-reboot", *cible, *options]
        self.q = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.journal = b""
        self.numero = 0

    def attend(self, motif, delai):
        fin = time.time() + delai
        while time.time() < fin:
            if motif in self.journal.replace(b"\r", b""):
                return True
            if select.select([self.q.stdout], [], [], 0.05)[0]:
                d = os.read(self.q.stdout.fileno(), 4096)
                if not d:
                    break
                self.journal += d
        return False

    def demarre(self, delai=60):
        return self.attend(b"# ", delai)

    def tape(self, texte):
        for c in texte.encode("latin-1"):
            self.q.stdin.write(bytes([c]))
            self.q.stdin.flush()
            time.sleep(0.003)

    def lance(self, commande, delai=30):
        """Rend (ce que la commande a ecrit, son code), ou ("", -1) si elle ne finit pas."""
        self.numero += 1
        self.journal = b""
        # le marqueur contient un calcul : la ligne renvoyee par le terminal ne le contient pas
        self.tape("%s; echo \"<$((%d+0)):$?>\"\n" % (commande, self.numero))
        if not self.attend(b"<%d:" % self.numero, delai):
            return "", -1
        fin = time.time() + 5             # le code et l'invite peuvent arriver apres le marqueur
        while time.time() < fin and not re.search(rb"<%d:\d+>[\s\S]*# " % self.numero, self.journal):
            self.attend(b"\0jamais\0", 0.1)
        texte = self.journal.replace(b"\r", b"").decode("latin-1")
        texte = texte[texte.index("\n") + 1:]
        m = re.search(r"<%d:(\d+)>" % self.numero, texte)
        return texte[:m.start()], int(m.group(1))

    def arrete(self):
        self.q.terminate()
        try:
            self.q.wait(10)
        except subprocess.TimeoutExpired:
            self.q.kill()
            self.q.wait()


def main(args):
    iso, options = None, []
    while args[:1] and args[0] in ("--iso", "--qemu") and len(args) > 1:
        if args[0] == "--iso":
            iso = args[1]
        else:
            options += shlex.split(args[1])
        args = args[2:]
    if not args or args[0].startswith("--"):
        print(__doc__, file=sys.stderr)
        return 2
    m = Machine(iso, options)
    try:
        if not m.demarre():
            print("qemu_sh: le noyau ne donne pas d'invite", file=sys.stderr)
            return 1
        rendu = 0
        for c in args:
            sortie, code = m.lance(c, 120)
            sys.stdout.write(sortie)
            if code < 0:
                print("qemu_sh: delai depasse : %s" % c, file=sys.stderr)
                return 1
            rendu = code or rendu
        return rendu
    finally:
        m.arrete()


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
