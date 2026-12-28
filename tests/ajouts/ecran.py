"""Relit un ecran de QEMU : capture par le moniteur, puis reconnaissance des caracteres avec la police."""
import os, re, socket, tempfile, time

def police(racine):
    """Les glyphes 5 x 7 de sys/dev/police.h (de l'espace au tilde), et les lettres accentuees de dev/ecran.c."""
    formes = {}
    texte = open(os.path.join(racine, "sys/dev/police.h"), encoding="ascii").read()
    glyphes = [tuple(map(int, m.split(","))) for m in re.findall(r"\{ ([0-9, ]+) \},", texte)]
    for code, rangees in enumerate(glyphes, 32):
        formes.setdefault(rangees, chr(code))
    return formes


def capture(moniteur):
    """Rend (largeur, hauteur, octets RVB) de l'ecran."""
    ppm = tempfile.NamedTemporaryFile(delete=False).name
    s = socket.socket(socket.AF_UNIX)
    s.connect(moniteur)
    s.sendall(("screendump %s\n" % ppm).encode())
    fin = time.time() + 10
    donnees = b""
    while time.time() < fin:
        time.sleep(0.3)
        donnees = open(ppm, "rb").read()
        champs = donnees.split(b"\n", 3)
        if len(champs) == 4:
            l, h = map(int, champs[1].split())
            if len(champs[3]) == l * h * 3:
                break
    s.close()
    os.unlink(ppm)
    return l, h, champs[3]


def lignes(racine, image):
    """Les 25 lignes de la console dessinee dans l'image (cellules de 8 x 16 centrees)."""
    l, h, px = image
    formes = police(racine)
    zoom = min(l // 640, h // 400)
    x0, y0 = (l - 640 * zoom) // 2, (h - 400 * zoom) // 2

    def allume(x, y, fond):
        i = ((y0 + y * zoom) * l + x0 + x * zoom) * 3
        return px[i:i + 3] != fond

    rendu = []
    for n in range(25):
        texte = ""
        for c in range(80):
            coin = ((y0 + n * 16 * zoom) * l + x0 + c * 8 * zoom) * 3
            fond = px[coin:coin + 3]                    # la colonne de gauche d'une lettre est vide
            bits = tuple(sum(allume(c * 8 + 2 + k, n * 16 + 1 + 2 * r, fond) << (4 - k) for k in range(5))
                         for r in range(7))
            texte += formes.get(bits, "?")
        rendu.append(texte.rstrip())
    return rendu
