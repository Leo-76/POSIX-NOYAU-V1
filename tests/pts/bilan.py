# apres compiler.py et executer.py : ecrit tests/pts/RESULTATS.md ; usage : bilan.py "nom de l'etape"
import json, collections, re, sys, os
I = os.path.dirname(os.path.abspath(__file__)); B = I + '/../../build'
r = json.load(open(B + '/pts.json')); e = json.load(open(B + '/exec.json'))
noms = {'code 0': 'PASS', 'code 1': 'FAIL', 'code 2': 'UNRESOLVED', 'code 4': 'UNSUPPORTED', 'code 5': 'UNTESTED'}
c = collections.Counter(noms.get(v, v) for v in e.values()); h = collections.Counter()
for n, k, d in r:
    if k == 'compilation':
        m = re.match(r'(\S+\.h): No such', d); h['en-tete absent : ' + m.group(1) if m else 'declaration, type ou constante manquante'] += 1
    if k == 'liaison': h['fonction absente de la bibliotheque'] += 1
ok = sum(k == 'ok' for n, k, d in r)
f = I + '/RESULTATS.md'; vieux = open(f).read() if os.path.exists(f) else ''
lignes = [l for l in vieux.split('\n') if re.match(r'\| [1-9] ', l) and not l.startswith('| ' + sys.argv[1] + ' ')]
lignes.append(f"| {sys.argv[1]} | {ok} | {c['PASS']} | {c['FAIL']} | {c['UNRESOLVED']} | {c['delai']} |")
open(f, 'w').write(f"# posixtestsuite 1.5.2 sur POSIX-NOYAU (QEMU)\n\n{len(r)} programmes.\n\n| etape | construits | PASS | FAIL | UNRESOLVED | delai |\n|---|--:|--:|--:|--:|--:|\n"
    + '\n'.join(lignes) + '\n')
open(B + '/pts-details.md', 'w').write('## Ce qui manque (premiere cause par fichier)\n\n| cause | nombre |\n|---|--:|\n' + ''.join(f'| {k} | {v} |\n' for k, v in h.most_common())
    + '\n## En echec ou non resolus\n\n' + ''.join(f'- {n} : {noms.get(v, v)}\n' for n, v in sorted(e.items()) if noms.get(v, v) not in ('PASS', 'UNSUPPORTED', 'UNTESTED')))
