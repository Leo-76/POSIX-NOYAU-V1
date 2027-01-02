#!/usr/bin/env python3
"""Verifie les regles du depot sur les fichiers suivis par git.
Usage : verifie_depot.py [racine]. Rend 1 s'il y a des fautes."""
import os, re, subprocess, sys

# seules les adresses qui ne designent personne en particulier sont admises
ADRESSE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}")
ADMISES = re.compile(r"@(users\.noreply\.github\.com|anthropic\.com|example\.(com|org|net))$")
# noms d'algorithmes SSH (sshd), qui ont la forme d'une adresse mais n'en sont pas
NOMS_SSH = ("chacha20-poly1305@" + "openssh.com", "curve25519-sha256@" + "libssh.org")
# code tiers : les mentions de droits de zlib portent les adresses de ses auteurs, et sa licence interdit de
# les retirer ; admises dans ces deux fichiers seulement
MENTIONS = {f: ("jloup@" + "gzip.org", "madler@" + "alumni.caltech.edu") for f in ("contrib/zlib/LICENSE", "contrib/zlib/zlib.h")}
AFFIRMATION = re.compile(r"\b(conformes?|certifiee?s?|certification)\b", re.I)
NEGATION = re.compile(r"\b(ne|non|pas|aucun|aucune|jamais)\b", re.I)
# le verificateur et son essai nomment les mots qu'ils cherchent
PARLE_DES_MOTS = ("tools/verifie_depot.py", "tests/ajouts/lot2.py")
SOURCES = (".c", ".h", ".S", ".py", ".sh", ".md", ".1", ".mk")


def fautes_de(nom, contenu):
    if not contenu.strip():
        yield 0, "fichier vide"
        return
    try:
        texte = contenu.decode("utf-8")
    except UnicodeDecodeError:
        return
    if "\r\n" in texte:
        yield 0, "fins de ligne CRLF"
    if nom.endswith(SOURCES) and not texte.endswith("\n"):
        yield 0, "pas de fin de ligne a la fin"
    for n, ligne in enumerate(texte.split("\n"), 1):
        for a in ADRESSE.finditer(ligne):
            if not ADMISES.search(a.group(0)) and a.group(0) not in NOMS_SSH + MENTIONS.get(nom, ()):
                yield n, "adresse : " + a.group(0)
        if nom not in PARLE_DES_MOTS and AFFIRMATION.search(ligne) and not NEGATION.search(ligne):
            yield n, "affirmation de conformite ou de certification"


def main(racine):
    liste = subprocess.run(["git", "-C", racine, "ls-files", "-z"], capture_output=True, check=True).stdout
    total = 0
    for nom in liste.decode().split("\0"):
        chemin = os.path.join(racine, nom)
        if not nom or os.path.islink(chemin) or not os.path.isfile(chemin):
            continue
        with open(chemin, "rb") as f:
            for ligne, faute in fautes_de(nom, f.read()):
                print("%s:%d: %s" % (nom, ligne, faute))
                total += 1
    print("verifie_depot : %d faute(s)" % total)
    return 1 if total else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
