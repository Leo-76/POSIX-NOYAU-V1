/* adb programme : examiner un executable et le suivre pas a pas. Pas de desassembleur.
   Commandes : adr:b  adr:d  :r [args]  :c  :s  :k  $r  $c  $b  $s  $q  adr[,n]?f  adr[,n]/f  adr/w valeur
   f : x (16 bits), X (32), q (64), d (decimal), c (caracteres), s (chaine), i (octets de code) */
#include <libc.h>
#include <debogue.h>
#include <symboles.h>

#define NPOINTS 16
static struct programme prog;
static const char *chemin;
static pid_t fils;
static struct { unsigned long adr; unsigned char octet; int pris; } points[NPOINTS];

static const char *nom_de(unsigned long a)
{
    static char t[128];
    long k = programme_cherche(&prog, a);
    if (k < 0 || a - prog.s[k].adresse > 0x10000) snprintf(t, sizeof t, "0x%lx", a);
    else if (a == prog.s[k].adresse) snprintf(t, sizeof t, "%s", prog.s[k].nom);
    else snprintf(t, sizeof t, "%s+0x%lx", prog.s[k].nom, a - prog.s[k].adresse);
    return t;
}
/* nombre ou symbole, avec +n ; 0 si inconnu */
static int adresse(const char **s, unsigned long *a)
{
    const char *p = *s;
    if (isdigit((unsigned char)*p)) { char *f; *a = strtoul(p, &f, 0); p = f; }
    else {
        char t[128];
        size_t n = 0;
        while ((isalnum((unsigned char)*p) || *p == '_' || *p == '.') && n < sizeof t - 1) t[n++] = *p++;
        t[n] = 0;
        long i = 0;
        while (i < prog.ns && strcmp(prog.s[i].nom, t)) i++;
        if (!n || i == prog.ns) return 0;
        *a = prog.s[i].adresse;
    }
    if (*p == '+') { char *f; *a += strtoul(p + 1, &f, 0); p = f; }
    *s = p;
    return 1;
}
static long pt(int req, unsigned long adr, unsigned long donnee) { return syscall(SYS_ptrace, req + 256L * fils, adr, donnee); }
/* un octet dans le fichier, d'apres les segments */
static int octet_fichier(unsigned long a, unsigned char *o)
{
    unsigned long phoff;
    unsigned short n;
    memcpy(&phoff, prog.d + 32, 8);
    memcpy(&n, prog.d + 56, 2);
    for (int i = 0; i < n && phoff + (i + 1) * 56 <= prog.n; i++) {
        struct { unsigned type, flags; unsigned long offset, vaddr, paddr, filesz, memsz, align; } h;
        memcpy(&h, prog.d + phoff + i * 56, sizeof h);
        if (h.type != 1 || a < h.vaddr || a - h.vaddr >= h.memsz) continue;
        unsigned long d = a - h.vaddr;
        *o = d < h.filesz && h.offset + d < prog.n ? prog.d[h.offset + d] : 0;
        return 1;
    }
    return 0;
}
static int lit_octet(int vivant, unsigned long a, unsigned char *o)
{
    if (!vivant) return octet_fichier(a, o);
    unsigned long mot;
    if (!fils || pt(PT_PEEK, a, (unsigned long)&mot)) return 0;
    *o = mot;
    for (int i = 0; i < NPOINTS; i++) if (points[i].pris == 2 && points[i].adr == a) *o = points[i].octet;
    return 1;
}
static int pose_octet(unsigned long a, unsigned char o)
{
    unsigned long mot;
    if (pt(PT_PEEK, a, (unsigned long)&mot)) return -1;
    return pt(PT_POKE, a, (mot & ~0xFFUL) | o) ? -1 : 0;
}
static int point_en(unsigned long a) { for (int i = 0; i < NPOINTS; i++) if (points[i].pris && points[i].adr == a) return i; return -1; }
static void plante(int i)
{
    unsigned char o;
    if (points[i].pris != 1 || !lit_octet(1, points[i].adr, &o)) return;
    if (!pose_octet(points[i].adr, 0xCC)) points[i].octet = o, points[i].pris = 2;
    else printf("point d'arret impossible en %s\n", nom_de(points[i].adr));
}
static void arrache(int i) { if (points[i].pris == 2 && fils && !pose_octet(points[i].adr, points[i].octet)) points[i].pris = 1; }
static void oublie(void) { fils = 0; for (int i = 0; i < NPOINTS; i++) if (points[i].pris) points[i].pris = 1; }
/* attend l'arret suivant ; rend le signal, ou 0 si le programme est fini */
static int attend(void)
{
    int s;
    if (waitpid(fils, &s, WUNTRACED) < 0) { perror("adb: wait"); oublie(); return 0; }
    if (WIFSTOPPED(s)) return WSTOPSIG(s);
    if (WIFEXITED(s)) printf("programme termine, code %d\n", WEXITSTATUS(s));
    else printf("programme tue par le signal %d\n", WTERMSIG(s));
    oublie();
    return 0;
}
static void montre_arret(int s, int pas)
{
    struct regs r;
    if (pt(PT_GETREGS, 0, (unsigned long)&r)) return;
    if (s == SIGTRAP && !pas && point_en(r.rip - 1) >= 0 && points[point_en(r.rip - 1)].pris == 2) {
        r.rip--;                                        /* revenir sur l'instruction remplacee */
        pt(PT_SETREGS, 0, (unsigned long)&r);
        printf("point d'arret : %s\n", nom_de(r.rip));
    } else if (s == SIGTRAP) printf("arret en %s\n", nom_de(r.rip));
    else printf("signal %d en %s\n", s, nom_de(r.rip));
}
/* franchit un eventuel point d'arret a l'adresse courante ; rend 0 si le programme finit la */
static int un_pas(int signal_)
{
    struct regs r;
    if (pt(PT_GETREGS, 0, (unsigned long)&r)) return 0;
    int i = point_en(r.rip);
    if (i >= 0) arrache(i);
    if (pt(PT_STEP, 0, signal_)) { perror("adb: ptrace"); return 0; }
    int s = attend();
    if (i >= 0 && s) plante(i);
    return s;
}
static int livrer;                                      /* le signal qui a arrete le programme */
static void continue_(void)
{
    struct regs r;
    if (!fils) { puts("aucun programme en cours"); return; }
    if (!pt(PT_GETREGS, 0, (unsigned long)&r) && point_en(r.rip) >= 0) {
        int s = un_pas(livrer);
        livrer = 0;
        if (!s) return;
        if (s != SIGTRAP) { livrer = s; montre_arret(s, 0); return; }
    }
    if (pt(PT_CONT, 0, livrer)) { perror("adb: ptrace"); return; }
    livrer = 0;
    int s = attend();
    if (!s) return;
    if (s != SIGTRAP) livrer = s;
    montre_arret(s, 0);
}
static void lance(char *args)
{
    char *v[32];
    int n = 0;
    v[n++] = (char *)chemin;
    for (char *m = strtok(args, " \t"); m && n < 31; m = strtok(NULL, " \t")) v[n++] = m;
    v[n] = NULL;
    if (fils) pt(PT_KILL, 0, 0), waitpid(fils, NULL, 0), oublie();
    fflush(stdout);
    fils = fork();
    if (fils < 0) { perror("adb: fork"); fils = 0; return; }
    if (!fils) {
        syscall(SYS_ptrace, PT_TRACEME, 0, 0);
        execv(chemin, v);
        perror(chemin);
        _exit(127);
    }
    livrer = 0;
    if (!attend()) return;                              /* l'arret qui suit exec */
    for (int i = 0; i < NPOINTS; i++) plante(i);
    continue_();
}
static void registres(void)
{
    struct regs r;
    if (!fils || pt(PT_GETREGS, 0, (unsigned long)&r)) { puts("aucun programme en cours"); return; }
    printf("rip %016lx  %s\n", r.rip, nom_de(r.rip));
    const struct { const char *n; unsigned long v; } t[] = {
        { "rax", r.rax }, { "rbx", r.rbx }, { "rcx", r.rcx }, { "rdx", r.rdx }, { "rsi", r.rsi }, { "rdi", r.rdi }, { "rbp", r.rbp },
        { "rsp", r.rsp }, { "r8 ", r.r8 }, { "r9 ", r.r9 }, { "r10", r.r10 }, { "r11", r.r11 }, { "r12", r.r12 }, { "r13", r.r13 },
        { "r14", r.r14 }, { "r15", r.r15 } };
    for (size_t i = 0; i < 16; i++) printf("%s %016lx%s", t[i].n, t[i].v, i % 3 == 2 || i == 15 ? "\n" : "  ");
}
/* la pile d'appels, en suivant rbp */
static void pile(void)
{
    struct regs r;
    if (!fils || pt(PT_GETREGS, 0, (unsigned long)&r)) { puts("aucun programme en cours"); return; }
    puts(nom_de(r.rip));
    unsigned long bp = r.rbp;
    long k = programme_cherche(&prog, r.rip);
    if (k >= 0 && r.rip - prog.s[k].adresse <= 1) {     /* prologue pas fini : l'appelant est encore au sommet */
        unsigned long retour;
        if (!pt(PT_PEEK, r.rsp + 8 * (r.rip - prog.s[k].adresse), (unsigned long)&retour)) printf("appele depuis %s\n", nom_de(retour));
    }
    for (int i = 0; i < 20 && bp; i++) {
        unsigned long suivant, retour;
        if (pt(PT_PEEK, bp, (unsigned long)&suivant) || pt(PT_PEEK, bp + 8, (unsigned long)&retour) || !retour) break;
        printf("appele depuis %s\n", nom_de(retour));
        if (suivant <= bp) break;
        bp = suivant;
    }
}
static void montre(int vivant, unsigned long a, long n, char f)
{
    int taille = f == 'x' ? 2 : f == 'X' || f == 'd' ? 4 : f == 'q' ? 8 : 1;
    printf("%s:", nom_de(a));
    for (long k = 0; k < n; k++) {
        if (f == 's') {
            unsigned char c;
            putchar(' ');
            for (int i = 0; i < 256; i++, a++) {
                if (!lit_octet(vivant, a, &c)) { puts(" illisible"); return; }
                if (!c) { a++; break; }
                putchar(isprint(c) ? c : '.');
            }
            continue;
        }
        unsigned long v = 0;
        for (int i = 0; i < taille; i++) {
            unsigned char c;
            if (!lit_octet(vivant, a + i, &c)) { puts(" illisible"); return; }
            v |= (unsigned long)c << (8 * i);
        }
        a += taille;
        if (f == 'd') printf(" %d", (int)v);
        else if (f == 'c') putchar(isprint((int)v) ? (int)v : '.');
        else printf(" %0*lx", 2 * taille, v);
    }
    putchar('\n');
}
static void commande(char *l)
{
    const char *s = l;
    unsigned long a = 0;
    int a_adresse = 0;
    while (*s == ' ') s++;
    if (*s == '$') {
        if (s[1] == 'r') registres();
        else if (s[1] == 'c') pile();
        else if (s[1] == 'b') { for (int i = 0; i < NPOINTS; i++) if (points[i].pris) puts(nom_de(points[i].adr)); }
        else if (s[1] == 's') { for (long i = 0; i < prog.ns; i++) if (prog.s[i].fonction) printf("%lx %s\n", prog.s[i].adresse, prog.s[i].nom); }
        else puts("?");
        return;
    }
    if (*s != ':') {
        if (!adresse(&s, &a)) { puts("adresse ou symbole inconnu"); return; }
        a_adresse = 1;
    }
    long n = 1;
    if (*s == ',') { char *f; n = strtol(s + 1, &f, 0); s = f; if (n < 1 || n > 1024) n = 1; }
    while (*s == ' ') s++;
    if (*s == ':') {
        if (s[1] == 'b' && a_adresse) {
            int i = point_en(a);
            if (i < 0) for (i = 0; i < NPOINTS && points[i].pris; i++) ;
            if (i == NPOINTS) { puts("trop de points d'arret"); return; }
            if (!points[i].pris) points[i].adr = a, points[i].pris = 1;
            if (fils) plante(i);
        } else if (s[1] == 'd' && a_adresse) {
            int i = point_en(a);
            if (i < 0) puts("pas de point d'arret ici");
            else arrache(i), points[i].pris = 0;
        } else if (s[1] == 'r') lance(l + (s + 2 - l));
        else if (s[1] == 'c') continue_();
        else if (s[1] == 's') {
            if (!fils) { puts("aucun programme en cours"); return; }
            int sig = un_pas(livrer);
            livrer = 0;
            if (sig && sig != SIGTRAP) livrer = sig;
            if (sig) montre_arret(sig, 1);
        } else if (s[1] == 'k') {
            if (fils) pt(PT_KILL, 0, 0), waitpid(fils, NULL, 0), oublie(), puts("tue");
        } else puts("?");
        return;
    }
    if (*s == '?' || *s == '/') {
        int vivant = *s == '/' && fils;
        char f = s[1] ? s[1] : 'X';
        if (f == 'w') {
            if (!vivant) { puts("ecriture : seulement dans un programme en cours (/w)"); return; }
            unsigned long v = strtoul(s + 2, NULL, 0), mot;
            if (pt(PT_PEEK, a, (unsigned long)&mot) || pt(PT_POKE, a, (mot & ~0xFFFFFFFFUL) | (v & 0xFFFFFFFF))) puts("ecriture impossible");
            return;
        }
        if (f == 'i') f = 'b', n = n == 1 ? 8 : n;
        montre(vivant, a, n, f);
        return;
    }
    printf("%s = 0x%lx\n", nom_de(a), a);
}
int main(int ac, char **av)
{
    if (ac != 2) { dprintf(2, "usage: adb programme\n"); return 2; }
    chemin = strchr(av[1], '/') ? av[1] : NULL;
    static char t[PATH_MAX];
    if (!chemin) snprintf(t, sizeof t, "./%s", av[1]), chemin = t;
    if (programme_lit(chemin, &prog)) { dprintf(2, "adb: %s : pas un programme\n", av[1]); return 1; }
    char l[512];
    int tty = isatty(0);
    for (;;) {
        if (tty) printf("> ");
        fflush(stdout);
        if (!fgets(l, sizeof l, stdin)) break;
        l[strcspn(l, "\n")] = 0;
        if (!strcmp(l, "$q")) break;
        if (*l) commande(l);
    }
    if (fils) pt(PT_KILL, 0, 0), waitpid(fils, NULL, 0);
    return 0;
}
