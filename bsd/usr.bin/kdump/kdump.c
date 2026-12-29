/* kdump [-T] [-f fichier] [-p pid] : lit les enregistrements de ktrace */
#include <libc.h>
#include <signal.h>
#include <sys/ktrace.h>
#include "../../../usr.bin/trace/noms.h"

static const char *appel(long n)
{
    static char t[24];
    for (size_t i = 0; i < sizeof noms / sizeof *noms; i++) if (noms[i].num == n) return noms[i].nom;
    snprintf(t, sizeof t, "appel_%ld", n);
    return t;
}

static const char *signal_de(int s)
{
    static char t[32];
    char court[16];
    if (sig2str(s, court)) snprintf(t, sizeof t, "%d", s);
    else snprintf(t, sizeof t, "SIG%s", court);
    return t;
}

static void texte(const unsigned char *d, int n)
{
    for (int i = 0; i < n; i++)
        if (d[i] >= ' ' && d[i] < 127 && d[i] != '"' && d[i] != '\\') putchar(d[i]);
        else printf("\\%03o", d[i]);
}

int main(int ac, char **av)
{
    const char *fichier = "ktrace.out";
    int heure = 0, pid = 0, c;
    while ((c = getopt(ac, av, "Tf:p:")) != -1) {
        if (c == 'T') heure = 1;
        else if (c == 'f') fichier = optarg;
        else if (c == 'p') pid = atoi(optarg);
        else { dprintf(2, "usage: kdump [-T] [-f fichier] [-p pid]\n"); return 1; }
    }
    FILE *f = fopen(fichier, "r");
    if (!f) { dprintf(2, "kdump: %s: %s\n", fichier, strerror(errno)); return 1; }
    for (;;) {
        struct ktr_header h;
        static union { unsigned char o[256]; struct ktr_syscall s; struct ktr_sysret r; struct ktr_psig g; } d;
        size_t lu = fread(&h, 1, sizeof h, f);
        if (!lu) break;
        if (lu != sizeof h || h.ktr_len < 0 || h.ktr_len > (int)sizeof d || fread(&d, 1, h.ktr_len, f) != (size_t)h.ktr_len) {
            dprintf(2, "kdump: %s: enregistrement incorrect\n", fichier);
            return 1;
        }
        if (pid && h.ktr_pid != pid) continue;
        h.ktr_comm[sizeof h.ktr_comm - 1] = 0;
        printf("%6d %-8s ", h.ktr_pid, h.ktr_comm);
        if (heure) printf("%ld.%06ld ", h.ktr_sec, h.ktr_usec);
        switch (h.ktr_type) {
        case KTR_SYSCALL:
            printf("CALL  %s(0x%lx,0x%lx,0x%lx,0x%lx)\n", appel(d.s.ktr_code), d.s.ktr_args[0], d.s.ktr_args[1],
                   d.s.ktr_args[2], d.s.ktr_args[3]);
            break;
        case KTR_SYSRET:
            printf("RET   %s ", appel(d.r.ktr_code));
            if (d.r.ktr_error) printf("-1 errno %ld %s\n", d.r.ktr_error, strerror((int)d.r.ktr_error));
            else if (d.r.ktr_retval > 0xfffff || d.r.ktr_retval < 0) printf("0x%lx\n", (unsigned long)d.r.ktr_retval);
            else printf("%ld\n", d.r.ktr_retval);
            break;
        case KTR_NAMEI:
            printf("NAMI  \""); texte(d.o, h.ktr_len); printf("\"\n");
            break;
        case KTR_PSIG:
            printf("PSIG  %s ", signal_de(d.g.ktr_signo));
            if (d.g.ktr_action == (unsigned long)SIG_DFL) printf("SIG_DFL");
            else if (d.g.ktr_action == (unsigned long)SIG_IGN) printf("SIG_IGN");
            else printf("intercepte 0x%lx", d.g.ktr_action);
            printf(" code=%d\n", d.g.ktr_code);
            break;
        case KTR_USER:
            printf("USER  %d \"", h.ktr_len); texte(d.o, h.ktr_len); printf("\"\n");
            break;
        default:
            printf("genre %d, %d octets\n", h.ktr_type, h.ktr_len);
        }
    }
    fclose(f);
    return 0;
}
