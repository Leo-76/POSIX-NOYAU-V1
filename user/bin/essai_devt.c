/* essais des outils de developpement : chaque controle lance un outil et compare ce qu'il ecrit */
#include <libc.h>
#include <posix.h>
#include <unistd.h>

static int essais, echecs;
static void ecrit(const char *nom, const char *texte) { FILE *f = fopen(nom, "w"); fputs(texte, f); fclose(f); }
/* la commande doit reussir et ecrire exactement "attendu" */
static void verifie(const char *nom, const char *commande, const char *attendu)
{
    static char recu[8192];
    fflush(stdout);
    FILE *f = popen(commande, "r");
    size_t n = f ? fread(recu, 1, sizeof recu - 1, f) : 0;
    recu[n] = 0;
    int r = f ? pclose(f) : -1;
    essais++;
    if (r != 0 || strcmp(recu, attendu)) {
        echecs++;
        printf("ECHEC %s (statut %d)\n--- recu\n%s--- attendu\n%s---\n", nom, r, recu, attendu);
    }
}
int main(void)
{
    if (system("mkdir -p /tmp/devt && cp /usr/share/devt/* /tmp/devt") || chdir("/tmp/devt")) return 1;

    /* make, lex, yacc et c17 ensemble */
    verifie("make calc", "make calc >journal 2>&1 || cat journal", "");
    verifie("calc", "printf '1+2*3\\n(4-10)/3\\n-5+1\\n2+\\n7\\n' | ./calc 2>err; cat err", "= 7\n= -2\n= -4\nligne rejetee\n= 7\nsyntax error\n");
    verifie("make a jour", "make calc", "make: 'calc' est a jour\n");
    verifie("make mots", "make mots >journal 2>&1 || cat journal", "");
    verifie("mots", "printf 'un deux, trois\\nquatre\\n' | ./mots", "4 2\n");
    verifie("make -n", "make -n salut", "echo bonjour\n");
    ecrit("m2", "A = a b\nA += c\nall: x.out\nx.out:\n\t@echo '$(A:%=<%>)' $@ > $@\n\t@cat $@\n");
    verifie("make -q avant", "make -f m2 -q; echo $?", "1\n");
    verifie("make macros", "make -f m2", "<a> <b> <c> x.out\n");
    verifie("make -q apres", "make -f m2 -q; echo $?", "0\n");

    /* ar, nm, strip */
    ecrit("un.c", "int un(void) { return 1; }\n");
    ecrit("deux_au_nom_tres_long.c", "int deux(void) { return 2; }\n");
    ecrit("p.c", "int un(void), deux(void);\nint main(void) { return un() + deux() - 3; }\n");
    verifie("ar -r", "c17 -c un.c deux_au_nom_tres_long.c && ar -rcv lib.a un.o deux_au_nom_tres_long.o", "a - un.o\na - deux_au_nom_tres_long.o\n");
    verifie("ar -t", "ar -t lib.a", "un.o\ndeux_au_nom_tres_long.o\n");
    verifie("nm", "nm -P -g lib.a | cut -d' ' -f1,2", "lib.a[un.o]:\nun T\nlib.a[deux_au_nom_tres_long.o]:\ndeux T\n");
    verifie("edition avec archive", "c17 -o p p.c lib.a && ./p && echo ok", "ok\n");
    verifie("ar -x -d", "mkdir x && cd x && ar -x ../lib.a && cmp un.o ../un.o && ar -d ../lib.a un.o && ar -t ../lib.a", "deux_au_nom_tres_long.o\n");
    verifie("strip", "cp un.o s.o && strip s.o p && ./p && nm -P s.o | cut -d' ' -f1,2", "un T\n");

    /* m4 */
    ecrit("t.m4", "define(`f', `$1+$1')dnl\nf(eval(6*7))\ndivert(1)fin\ndivert(0)ifelse(len(abc), 3, oui, non) translit(abc, a-c, A-C)\n");
    verifie("m4", "m4 t.m4", "42+42\noui ABC\nfin\n");

    /* patch : les trois formats et ed (le diff du systeme n'a pas d'options) */
    ecrit("a", "un\ndeux\ntrois\nquatre\n");
    ecrit("b", "un\n2\ntrois\nquatre\ncinq\n");
    ecrit("du", "--- a\n+++ c\n@@ -1,4 +1,5 @@\n un\n-deux\n+2\n trois\n quatre\n+cinq\n");
    ecrit("dc", "*** a\n--- c\n***************\n*** 1,4 ****\n  un\n! deux\n  trois\n  quatre\n--- 1,5 ----\n  un\n! 2\n  trois\n  quatre\n+ cinq\n");
    ecrit("de", "4a\ncinq\n.\n2c\n2\n.\n");
    verifie("patch -u", "cp a c && patch -i du c >/dev/null && cmp b c && patch -R -i du c >/dev/null && cmp a c && echo ok", "ok\n");
    verifie("patch -c", "cp a c && patch -i dc c >/dev/null && cmp b c && echo ok", "ok\n");
    verifie("patch normal", "diff a b > d; cp a c && patch c < d >/dev/null && cmp b c && echo ok", "ok\n");
    verifie("patch -e", "cp a c && patch -e -i de c >/dev/null && cmp b c && echo ok", "ok\n");

    /* diff : ses sorties reappliquees par patch */
    ecrit("s", "un\ndeux\ntrois");
    ecrit("t", "un\n.\ntrois\nquatre\n");
    verifie("diff normal", "diff s t; test $? = 1 && diff s s && echo pareils", "2,3c2,4\n< deux\n< trois\n\\ No newline at end of file\n---\n> .\n> trois\n> quatre\npareils\n");
    verifie("diff -u", "diff -u s t > d; cp s c && patch -i d c >/dev/null && cmp t c && echo ok", "ok\n");
    verifie("diff -c", "diff -c a b > d; cp a c && patch -i d c >/dev/null && cmp b c && echo ok", "ok\n");
    verifie("diff -e", "diff -e a t > d; cp a c && patch -e -i d c >/dev/null && cmp t c && echo ok", "ok\n");
    ecrit("s", "a  b \n");
    ecrit("t", "a b\n");
    verifie("diff -b", "diff -b s t && echo pareils", "pareils\n");
    verifie("diff -r", "mkdir -p r1/s r2/s && echo 1 > r1/s/f && echo 2 > r2/s/f && echo > r1/seul; diff -r r1 r2; test $? = 1", "diff -r r1/s/f r2/s/f\n1c1\n< 1\n---\n> 2\nOnly in r1: seul\n");

    /* awk */
    ecrit("data", "pomme 3 2\npoire 5 1\npomme 2 2\n");
    verifie("awk somme", "awk '{s[$1] += $2 * $3} END {for (k in s) print k, s[k]}' data | sort", "poire 5\npomme 10\n");
    verifie("awk fonctions", "awk 'function f(n) { return n < 2 ? 1 : n * f(n - 1) } BEGIN { printf \"%d %.3f %s %s\\n\", f(6), sqrt(2), toupper(\"ab\"), substr(\"bonjour\", 2, 3) }'", "720 1.414 AB onj\n");
    verifie("awk gsub getline", "awk 'BEGIN { s = \"a.b.c\"; n = gsub(/\\./, \"-\", s); \"echo ici\" | getline v; print n, s, v }'", "2 a-b-c ici\n");
    verifie("awk -F -v", "printf 'a:b:c\\n' | awk -F: -v x=1 '{ $2 = x; print $0, NF }'", "a 1 c 3\n");

    /* cflow, ctags, cxref */
    ecrit("g.c", "static int f(int x)\n{\n    return x;\n}\nint main(void)\n{\n    return f(0);\n}\n");
    verifie("cflow", "cflow g.c", "1 main: int(), <g.c 5>\n2 \tf: static int(), <g.c 1>\n");
    verifie("ctags", "ctags g.c && cut -f1,2 tags", "Mg\tg.c\nf\tg.c\n");
    verifie("cxref", "cxref -s g.c | awk '$1 == \"f\" { print $1, $3, $4 }'", "f - *1\nf main 7\n");

    printf("essai_devt : %d/%d\n", essais - echecs, essais);
    return echecs != 0;
}
