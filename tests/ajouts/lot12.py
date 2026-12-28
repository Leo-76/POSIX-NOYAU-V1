# lot 12 : adb (ptrace), prof et lint
_ecrit("/tmp/c.c", """int total;
static int carre(int x) { return x * x; }
int boucle(int n) { int s = 0; for (int i = 0; i < n; i++) s += carre(i); return s; }
int main(void) { total = boucle(10); return total % 256; }""")
essai("adb : construit le programme avec ses symboles", "cd /tmp && c17 -c c.c && ld -o c c.o /usr/lib/c17.o && nm c | grep boucle; cd /", "boucle", delai=90)
essai("adb : point d'arret, pile, registres, pas", "cd /tmp && printf 'carre:b\\n:r\\n$c\\n$r\\n:s\\ncarre:d\\n:c\\n$q\\n' | adb c; cd /",
      "point d'arret : carre", "appele depuis boucle", "rip ", "arret en carre+", "code 29", delai=60)
essai("adb : lire et ecrire la memoire", "cd /tmp && printf 'main:b\\n:r\\ntotal/d\\n:c\\n$q\\n' | adb c; printf 'main?i\\nnimporte:b\\n' | adb c; cd /",
      "total: 0", "main:", "inconnu", delai=60)
essai("adb : modifier une variable", "cd /tmp && printf 'boucle:b\\n:r\\ntotal/w 7\\ntotal/d\\n$q\\n' | adb c; cd /", "total: 7", delai=60)
_ecrit("/tmp/l.c", """static unsigned long dur(unsigned long n) { unsigned long s = 1; while (n--) s = s * 31 + n; return s; }
int main(void) { return dur(150000000UL) == 0; }""")
essai("prof : la fonction qui calcule", "cd /tmp && c17 -c l.c && ld -o l l.o /usr/lib/c17.o && prof ./l; cd /", "releve", "dur", delai=120)
_ecrit("/tmp/m.c", """#include <stdio.h>
static void jamais(void) { }
static int f(int a) { int inutile; if (a = 2) return 1; return 0; a++; }
int g(int a) { a++; }
int main(void) { printf("%d %d\\n", f(1)); if (g(2)); return 0; }""")
essai("lint : les remarques", "lint /tmp/m.c", "jamais utilisee : jamais", "inutile", "affectation dans une condition", "jamais atteinte",
      "sans return : g", "different du format", "if sans instruction", code=1)
_ecrit("/tmp/n.c", """#include <stdio.h>
int main(void) { int x = 2, y; y = x * 3; printf("%d %s\\n", y, "a"); if ((x = y)) return 0; return 1; }""")
essai("lint : rien a dire", "lint /tmp/n.c")
