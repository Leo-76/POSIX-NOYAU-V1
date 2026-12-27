# controles faits sur la machine qui construit, avant le demarrage


def _noyau(nom):
    texte = open(os.path.join(racine, "sys/dev/claviers.h")).read()
    return [int(x) for x in re.search(r"kb_%s\[0x59\] = \{([^}]*)\}" % nom, texte).group(1).split(",")]


def _fichier(nom):
    t = [[0] * 0x59 for _ in range(3)]
    for l in open(os.path.join(racine, "share/claviers/%s.kbd" % nom)):
        m = l.split()
        if len(m) == 4 and m[0].isdigit():
            for i in range(3):
                t[i][int(m[0])] = int(m[i + 1][1:]) if len(m[i + 1]) > 1 else ord(m[i + 1])
    return t


for _nom, _court in (("us", "us"), ("fr", "az")):
    verifie("clavier %s.kbd identique a la table du noyau" % _nom,
            _fichier(_nom) == [_noyau(_court + s) for s in ("_n", "_m", "_a")])
