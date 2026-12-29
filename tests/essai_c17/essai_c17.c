/* essais de c17 : compile les programmes de /usr/share/c17, les lance, puis verifie les refus */
#include <libc.h>
#include <posix.h>
#include <unistd.h>

static int essais, echecs;
static void verifie(const char *nom, int ok) { essais++; if (!ok) { echecs++; printf("ECHEC %s\n", nom); } }
static int lance(const char *commande)
{
    fflush(stdout);
    int r = system(commande);
    return WIFEXITED(r) ? WEXITSTATUS(r) : -1;
}
static void ecrit(const char *nom, const char *texte) { FILE *f = fopen(nom, "w"); fputs(texte, f); fclose(f); }
/* la compilation doit echouer avec un message qui contient "attendu" */
static void refuse(const char *source, const char *attendu)
{
    ecrit("/tmp/r.c", source);
    int r = lance("c17 -o /tmp/r /tmp/r.c 2>/tmp/r.err");
    char m[512] = { 0 };
    FILE *f = fopen("/tmp/r.err", "r");
    if (f) { fread(m, 1, sizeof m - 1, f); fclose(f); }
    int ok = r == 1 && strstr(m, attendu);
    if (!ok) printf("  statut %d, message : %s\n", r, m);
    verifie(attendu, ok);
}
int main(void)
{
    verifie("compile entiers", lance("c17 -o /tmp/entiers /usr/share/c17/entiers.c") == 0);
    verifie("lance entiers", lance("/tmp/entiers") == 0);
    verifie("compile donnees", lance("c17 -o /tmp/donnees /usr/share/c17/donnees.c") == 0);
    verifie("lance donnees", lance("/tmp/donnees") == 0);
    verifie("compile systeme", lance("c17 -o /tmp/systeme /usr/share/c17/systeme.c /usr/share/c17/autre.c -lpthread") == 0);
    verifie("lance systeme", lance("/tmp/systeme") == 0);
    verifie("compile structures", lance("c17 -o /tmp/structures /usr/share/c17/structures.c") == 0);
    verifie("lance structures", lance("/tmp/structures") == 0);
    verifie("compile virgule", lance("c17 -o /tmp/virgule /usr/share/c17/virgule.c -lm") == 0);
    verifie("lance virgule", lance("/tmp/virgule") == 0);
    verifie("compile langage", lance("c17 -o /tmp/langage /usr/share/c17/langage.c") == 0);
    verifie("lance langage", lance("/tmp/langage") == 0);
    verifie("compile ancien", lance("c17 -o /tmp/ancien /usr/share/c17/ancien.c") == 0);
    verifie("lance ancien", lance("/tmp/ancien") == 0);
    verifie("compile variable", lance("c17 -o /tmp/variable /usr/share/c17/variable.c") == 0);
    verifie("lance variable", lance("/tmp/variable") == 0);
    verifie("compile fils_locaux", lance("c17 -o /tmp/fils /usr/share/c17/fils_locaux.c -lpthread") == 0);
    verifie("lance fils_locaux", lance("/tmp/fils") == 0);
    verifie("-c _Thread_local", lance("cd /tmp && c17 -c /usr/share/c17/fils_locaux.c && c17 -o f2 fils_locaux.o -lpthread && ./f2 >/dev/null") == 0);
    refuse("int main(void){_Thread_local int x; return 0;}", "static ou extern");
    verifie("compile atomiques", lance("c17 -o /tmp/atomiques /usr/share/c17/atomiques.c -lpthread") == 0);
    verifie("lance atomiques", lance("/tmp/atomiques") == 0);
    refuse("struct s { int a; }; _Atomic struct s v; int main(void){return 0;}", "_Atomic que pour");
    verifie("compile assembleur", lance("c17 -o /tmp/asm /usr/share/c17/assembleur.c") == 0);
    verifie("lance assembleur", lance("/tmp/asm") == 0);
    refuse("int main(void){__asm__(\"inconnue\"); return 0;}", "instruction inconnue");
    refuse("int main(void){int x; __asm__(\"nop\" : \"=x\"(x)); return 0;}", "contrainte non compilee");
    verifie("compile etendu", lance("c17 -o /tmp/etendu /usr/share/c17/etendu.c -lm") == 0);
    verifie("lance etendu", lance("/tmp/etendu") == 0);
    verifie("compile complexe", lance("c17 -o /tmp/complexe /usr/share/c17/complexe.c -lm") == 0);
    verifie("lance complexe", lance("/tmp/complexe") == 0);
    refuse("int main(void){double _Complex z = 1; return z < 2;}", "que par == et !=");
    verifie("compile tgmath", lance("c17 -o /tmp/tgmath /usr/share/c17/tgmath.c -lm") == 0);
    verifie("lance tgmath", lance("/tmp/tgmath") == 0);
    verifie("-c", lance("cd /tmp && c17 -c /usr/share/c17/systeme.c /usr/share/c17/autre.c && c17 -o s2 systeme.o autre.o && ./s2 >/dev/null") == 0);
    verifie("-D -U -I -E", lance("cd /tmp && printf 'A B __LINE__\\n' > e.c && test \"$(c17 -E -DA=1 -D B=deux e.c)\" = '1 deux 1' && test \"$(c17 -E -DA -UA e.c)\" = 'A B 1'") == 0);
    verifie("a.out et entree standard", lance("cd /tmp && echo 'int main(void){return 7;}' | c17 - && ./a.out; test $? = 7") == 0);
    refuse("int main(void){return x;}", "nom non declare : x");
    refuse("int main(void){return f();}", "fonction non declaree : f");
    refuse("int f(void); int main(void){return f();}", "reference indefinie vers f");
    refuse("int main(void){return 0}", "attendu avant");
    refuse("union u { long double x; int i; } f(void); int main(void){f(); return 0;}", "union avec long double");
    refuse("int main(void){double d = 1; return d % 2;}", "valeur entiere attendue");
    refuse("int main(void){double d = 1; int *p = 0; p = d; return 0;}", "pointeur et un nombre a virgule");
    refuse("struct s { int a : 3; } v; int main(void){int *p = &v.a; return 0;}", "adresse d'un champ de bits");
    refuse("int main(void){return ({ 1; });}", "expression attendue");
    refuse("struct s { int a : 33; }; int main(void){return 0;}", "largeur de champ de bits");
    refuse("int n = 3; int t[n]; int main(void){return 0;}", "taille variable hors d'une fonction");
    refuse("int main(void){int n = 3; static int t[n]; return 0;}", "static ni extern");
    refuse("#include <absent.h>\nint main(void){return 0;}", "absent.h");
    refuse("#error volontaire\n", "volontaire");
    refuse("int main(void){return 0;} int main(void){return 1;}", "redefinition");
    printf("essai_c17 : %d/%d\n", essais - echecs, essais);
    return echecs != 0;
}
