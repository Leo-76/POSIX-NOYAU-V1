#!/usr/bin/env python3
"""Compile contrib/ avec la chaine et la bibliotheque de V1, puis fait l'edition des liens.
Ne lance rien : un programme lie n'est pas pour autant un programme essaye.
Usage : contrib.py [--rapport fichier.md], les reglages venant de `make contrib` (CC, LD, AR, NM, OBJDUMP, UFLAGS)."""
import concurrent.futures, glob, os, re, shlex, subprocess, sys

racine = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(racine)
os.environ["LC_ALL"] = "C"                    # les raisons sont lues dans les messages anglais
CC = os.environ["CC"]
LD = os.environ["LD"]
AR = os.environ["AR"]
NM = os.environ["NM"]
OBJDUMP = os.environ["OBJDUMP"]
UFLAGS = shlex.split(os.environ["UFLAGS"])
SORTIE = "build/contrib"
LIBC = ["build/u/" + n + ".o" for n in os.environ["LIBNOMS"].split()]
STRICT = ["-Werror=implicit-function-declaration", "-Werror=implicit-int", "-Werror=int-conversion",
          "-Werror=incompatible-pointer-types"]

# nom : (options, fichiers des bibliotheques, fichiers des programmes, modules communs aux programmes)
def g(*motifs):
    return sorted({f for m in motifs for f in glob.glob("contrib/" + m, recursive=True)})

PROJETS = {
    "bsd-kernel": (["-std=c11", "-Icontrib/bsd-kernel/src", "-Icontrib/bsd-kernel/tests"],
                   g("bsd-kernel/src/*.c"), g("bsd-kernel/tests/test_*.c")),
    "bsd43": (["-std=c11", "-Icontrib/bsd43/src", "-Icontrib/bsd43/essais"],
              g("bsd43/src/*.c"), g("bsd43/essais/e_*.c")),
    "pile-tcpip": (["-std=gnu11", "-Icontrib/pile-tcpip/include"],
                   g("pile-tcpip/src/*.c"), g("pile-tcpip/app/*.c", "pile-tcpip/tests/*.c")),
    "v-17": (["-std=gnu11", "-fno-builtin", "-frounding-math", "-fno-delete-null-pointer-checks", "-Icontrib/v-17/include"],
             g("v-17/src/*.c", "v-17/src/*.S"), g("v-17/utils/*.c", "v-17/tests/*.c")),
    "v-24": (["-std=gnu17", "-D_GNU_SOURCE", "-fno-builtin", "-frounding-math", "-Icontrib/v-24/include"],
             g("v-24/src/*/*.c"), g("v-24/tests/*.c")),
    "v-bsd": (["-std=gnu11", "-Icontrib/v-bsd/include", "-Icontrib/v-bsd/db"],
              g("v-bsd/lib/*.c", "v-bsd/db/db.c"),
              g("v-bsd/ch*/*.c", "v-bsd/server/*.c", "v-bsd/pty/*.c", "v-bsd/print/*.c", "v-bsd/db/t_*.c",
                "v-bsd/exercises/*/*.c")),
}
# les fichiers d'un meme programme
GROUPES = {"contrib/v-17/utils/sh": g("v-17/utils/sh/*.c")}


def lance(args):
    return subprocess.run(args, capture_output=True, text=True)


def appels_surs():
    """Les appels dont la fonction de la libc de V1 passe ses arguments tels quels : eux seuls ont, pour syscall(),
    le numero et le sens attendus."""
    surs = {"read", "write", "open", "sync", "getgroups", "setgroups"}
    for f in glob.glob("lib/libc/base/*.c"):
        nom = os.path.basename(f)[:-2]
        if re.search(r"\b%s\([^)]*\)\s*\{\s*return S\d\(%s\b" % (nom, nom), open(f).read()):
            surs.add(nom)
    return surs


def entete_syscall():
    """sys/syscall.h de la cible contrib : les autres noms SYS_ de abi.h sont rendus inutilisables."""
    tous = sorted(set(re.findall(r"\bSYS_(\w+)", open("include/abi.h").read())))
    surs = appels_surs()
    lignes = ["/* fabrique par tools/contrib.py */", "#include <libc.h>",
              "/* la syscall() de V1 prend trois arguments : on complete avec des zeros ; au-dela, erreur */",
              "#define __NB(_0, _1, _2, _3, N, ...) N",
              "#define __COLLE_(a, b) a##b", "#define __COLLE(a, b) __COLLE_(a, b)",
              "#define __S0(n) (syscall)((n), 0, 0, 0)",
              "#define __S1(n, a) (syscall)((n), (long)(a), 0, 0)",
              "#define __S2(n, a, b) (syscall)((n), (long)(a), (long)(b), 0)",
              "#define __S3(n, a, b, c) (syscall)((n), (long)(a), (long)(b), (long)(c))",
              "#define syscall(n, ...) __COLLE(__S, __NB(0, ##__VA_ARGS__, 3, 2, 1, 0))(n, ##__VA_ARGS__)"]
    lignes += ["#define SYS_%s __appel_%s_non_admis" % (n, n) for n in tous if n not in surs]
    os.makedirs(SORTIE + "/include/sys", exist_ok=True)
    open(SORTIE + "/include/sys/syscall.h", "w").write("\n".join(lignes) + "\n")


def cause(texte):
    """La premiere erreur, ramenee a une raison lisible."""
    m = re.search(r"fatal error: ([^:]+): No such file", texte)
    if m:
        return "en-tete absent : " + m.group(1)
    if 'macro "__S0" passed' in texte:
        return "appel systeme a plus de trois arguments (la syscall() de V1 en prend trois)"
    m = re.search(r"__appel_(\w+?)_non_admis", texte)
    if m:
        return "appel systeme non admis : SYS_" + m.group(1)
    m = re.search(r"error: (.*)", texte)
    if not m:
        return "echec"
    r = m.group(1).replace("‘", "'").replace("’", "'")
    r = re.sub(r" \[-W[^\]]*\]|;.*| \{aka[^}]*\}", "", r)
    a = re.match(r"'(SYS_\w+)' undeclared", r)
    if a:
        return "appel systeme absent de V1 : " + a.group(1)
    a = re.match(r"(?:implicit declaration of function )'(\w+)'", r)
    if a:
        return "fonction absente de la libc de V1 : " + a.group(1)
    return r


def compile_un(projet, src):
    obj = "%s/o/%s.o" % (SORTIE, src[len("contrib/"):])
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    if os.path.exists(obj):
        os.unlink(obj)
    options = PROJETS[projet][0]
    r = lance([CC, *[u for u in UFLAGS if not u.startswith("-I")], "-I" + SORTIE + "/include", "-Itargets/contrib",
               *options, "-Iinclude", *STRICT, "-c", src, "-o", obj])
    if r.returncode:
        return src, None, cause(r.stderr)
    # l'instruction syscall est la porte du noyau Linux ; V1 passe par int 0x80
    if re.search(r"\tsyscall\b", lance([OBJDUMP, "-d", obj]).stdout):
        os.unlink(obj)
        return src, None, "instruction syscall de Linux dans le code"
    return src, obj, None


def symboles(objets):
    """{objet : (definis, attendus)}"""
    t = {o: (set(), set()) for o in objets}
    for i in range(0, len(objets), 200):
        for ligne in lance([NM, "-A", "-g", *objets[i:i + 200]]).stdout.splitlines():
            nom, reste = ligne.split(":", 1)
            if nom not in t:                    # membre d'une archive
                nom, reste = reste.split(":", 1)
                nom = objets[i]
            genre, symbole = reste.split()[-2:]
            if genre == "U":
                t[nom][1].add(symbole)
            elif genre not in "wv":
                t[nom][0].add(symbole)
    return t


ATTENDUS = {}


def manque(noms, projet, fichier):
    """Raison d'un symbole absent : soit un fichier exclu le definissait, soit il n'existe pas dans V1."""
    px = sorted(n for n in noms if n.startswith("px_"))
    autres = sorted(noms - set(px))
    if autres and projet in ("v-24", "v-17", "pile-tcpip", "bsd43", "bsd-kernel"):
        return "symboles sans definition : " + ", ".join(autres[:3])
    ATTENDUS[fichier] = " (" + ", ".join(px[:2] or autres[:2]) + ")"
    return "depend d'un fichier de contrib/%s lui-meme exclu" % projet


# l'aide du compilateur (long double sur 128 bits, etc.) : fournie avec lui, pas avec V1
LIBGCC = lance([CC, "-print-libgcc-file-name"]).stdout.strip()


def suite(projet, archive, t):
    a = [archive] if t else []
    # v-17 refait des fonctions que la libc de V1 a deja : celles de V1 sont gardees (pas de melange d'allocateurs),
    # l'archive ne sert que pour ce qui manque
    return ["--allow-multiple-definition", *LIBC, *a, LIBGCC] if projet == "v-17" else [*a, *LIBC, LIBGCC]


def main():
    entete_syscall()
    fichiers = [(p, f) for p, (_, libs, progs) in PROJETS.items() for f in libs + progs]
    fichiers += [("v-17", f) for f in GROUPES["contrib/v-17/utils/sh"]]
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as ex:
        faits = {src: (obj, pourquoi) for src, obj, pourquoi in ex.map(lambda x: compile_un(*x), fichiers)}
    exclus = {s: p for s, (o, p) in faits.items() if not o}
    socle = symboles(LIBC + ["build/u/crt0.o"])
    fournis = set().union(*(d for d, _ in socle.values())) | {"_GLOBAL_OFFSET_TABLE_", "__ehdr_start",
                                                              "__tdata_start", "__tdata_end", "__tbss_end"}
    fournis |= set().union(*(d for d, _ in symboles([LIBGCC]).values()))
    script = open("lib/libc/user.ld").read()
    fournis |= set(re.findall(r"^\s*(?:PROVIDE\w*\()?\s*(\w+)\s*=", script, re.M))
    bilan = {}
    for projet, (_, libs, progs) in PROJETS.items():
        objets = [faits[f][0] for f in libs if faits[f][0]]
        t = symboles(objets)
        # un objet de bibliotheque ne reste que si tout ce qu'il attend existe, jusqu'au point fixe
        while True:
            definis = fournis.union(*(t[o][0] for o in t))
            perdus = [o for o in t if t[o][1] - definis]
            if not perdus:
                break
            for o in perdus:
                src = "contrib/" + o[len(SORTIE) + 3:-2]
                exclus[src] = manque(t[o][1] - definis, projet, src[len("contrib/"):])
                del t[o]
        archive = "%s/lib%s.a" % (SORTIE, projet)
        if os.path.exists(archive):
            os.unlink(archive)
        for o in sorted(t):
            subprocess.run([AR, "qS", archive, o], check=True)
        if t:
            subprocess.run([AR, "s", archive], check=True)
        lies = 0
        groupes = [(f, [f]) for f in progs] + ([("contrib/v-17/utils/sh", GROUPES["contrib/v-17/utils/sh"])]
                                               if projet == "v-17" else [])
        for nom, sources in groupes:
            manquants = [s for s in sources if not faits[s][0]]
            if manquants:
                if nom not in exclus:
                    exclus[nom] = "programme non lie : " + faits[manquants[0]][1]
                continue
            prog = "%s/bin/%s" % (SORTIE, nom[len("contrib/"):].removesuffix(".c"))
            os.makedirs(os.path.dirname(prog), exist_ok=True)
            r = lance([LD, "-static", "-s", "--gc-sections", "-z", "max-page-size=0x1000", "-T", "lib/libc/user.ld",
                       "-o", prog, "build/u/crt0.o", *[faits[s][0] for s in sources], *suite(projet, archive, t)])
            if r.returncode:
                refs = sorted(set(re.findall(r"undefined reference to [`']([^']+)'", r.stderr)))
                exclus[nom] = manque(set(refs), projet, nom[len("contrib/"):]) if refs else r.stderr.strip().splitlines()[-1]
            else:
                lies += 1
        bilan[projet] = (len(libs), len(t), len(groupes), lies)
    lignes = ["| Dossier | Fichiers de bibliothèque liables | Programmes liés |", "|---|---|---|"]
    lignes += ["| `%s` | %d / %d | %d / %d |" % (p, b, a, d, c) for p, (a, b, c, d) in bilan.items()]
    tot = [sum(x[i] for x in bilan.values()) for i in range(4)]
    lignes.append("| total | %d / %d | %d / %d |" % (tot[1], tot[0], tot[3], tot[2]))
    print("\n".join(lignes))
    raisons = {}
    for f, r in exclus.items():
        raisons.setdefault(r, []).append(f[len("contrib/"):])
    ordre = sorted(raisons.items(), key=lambda x: (-len(x[1]), x[0]))
    texte = ["# contrib/ avec les outils de V1", "",
             "Relevé produit par `python3 tools/contrib.py --rapport docs/contrib.md` (via `make contrib`, avec",
             "`CONTRIB=\"--rapport docs/contrib.md\"`). Compilation et édition de liens avec la bibliothèque de V1 ;",
             "**rien n'est exécuté** : un programme lié peut encore mal se comporter sous V1.", "", *lignes, "",
             "## Exclus, par raison", ""]
    for r, noms in ordre:
        texte += ["### %s (%d)" % (r.replace("*", "\\*"), len(noms)), "", " ".join("`%s`%s" % (n, ATTENDUS.get(n, "")) for n in sorted(noms)), ""]
    open(SORTIE + "/rapport.md", "w").write("\n".join(texte))
    if "--rapport" in sys.argv:
        open(sys.argv[sys.argv.index("--rapport") + 1], "w").write("\n".join(texte))
    print("%d exclus ; raisons : %s/rapport.md" % (len(exclus), SORTIE))


main()
