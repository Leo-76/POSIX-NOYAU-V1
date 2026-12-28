#include "../textes.h"
#include "../fichiers.h"
#include "../terminal_divers.h"
#include "../../printf.h"
#include "../terminal.h"
#include "../inspection.h"
#include "../ed.h"
#include "../pax.h"
#include "../bc.h"
#include "../archives.h"
#include "../systeme.h"
#include "../posix2024.h"
static int fait_outil(const char *c, int ac, char **av)
{
#define EST_(x) (!strcmp(c, x))
    if (EST_("file")) return fait_file(ac, av);
    if (EST_("pathchk")) return fait_pathchk(ac, av);
    if (EST_("getconf")) return fait_getconf(ac, av);
    if (EST_("time")) return fait_time(ac, av);
    if (EST_("uuencode")) return fait_uuencode(ac, av);
    if (EST_("uudecode")) return fait_uudecode(ac, av);
    if (EST_("strings")) return fait_strings(ac, av);
    if (EST_("tsort")) return fait_tsort(ac, av);
    if (EST_("expand")) return fait_expand(ac, av, 0);
    if (EST_("unexpand")) return fait_expand(ac, av, 1);
    if (EST_("asa")) return fait_asa(ac, av);
    if (EST_("logger")) return fait_logger(ac, av);
    if (EST_("locale")) return fait_locale(ac, av);
    if (EST_("mesg")) return fait_mesg(ac, av);
    if (EST_("kill")) return fait_kill(ac, av);
    if (EST_("printf")) return fmt_printf(ac, av);
    if (EST_("pr")) return fait_pr(ac, av);
    if (EST_("ed")) return fait_ed(ac, av);
    if (EST_("tput")) return fait_tput(ac, av);
    if (EST_("tabs")) return fait_tabs(ac, av);
    if (EST_("tic")) return fait_tic(ac, av);
    if (EST_("infocmp")) return fait_infocmp(ac, av);
    if (EST_("untic")) return fait_untic(ac, av);
    if (EST_("pax")) return fait_pax(ac, av);
    if (EST_("bc")) return fait_bc(ac, av);
    if (EST_("link")) return fait_link(ac, av);
    if (EST_("df")) return fait_df(ac, av);
    if (EST_("id")) return fait_id(ac, av);
    if (EST_("nice")) return fait_nice(ac, av);
    if (EST_("renice")) return fait_renice(ac, av);
    if (EST_("fuser")) return fait_fuser(ac, av);
    if (EST_("unlink")) return fait_unlink(ac, av);
    if (EST_("what")) return fait_what(ac, av);
    if (EST_("csplit")) return fait_csplit(ac, av);
    if (EST_("compress")) return fait_compress(ac, av, 0);
    if (EST_("uncompress")) return fait_compress(ac, av, 1);
    if (EST_("zcat")) return fait_compress(ac, av, 2);
    if (EST_("sort")) return fait_sort(ac, av);
    if (EST_("uniq")) return fait_uniq(ac, av);
    if (EST_("cut")) return fait_cut(ac, av);
    if (EST_("tr")) return fait_tr(ac, av);
    if (EST_("tail")) return fait_tail(ac, av);
    if (EST_("nl")) return fait_nl(ac, av);
    if (EST_("grep")) return fait_grep(ac, av);
    if (EST_("sed")) return fait_sed(ac, av);
    if (EST_("expr")) return fait_expr(ac, av);
    if (EST_("find")) return fait_find(ac, av);
    if (EST_("xargs")) return fait_xargs(ac, av);
    if (EST_("cmp")) return fait_cmp(ac, av);
    if (EST_("od")) return fait_od(ac, av);
    if (EST_("date")) return fait_date(ac, av);
    if (EST_("wc")) return fait_wc(ac, av);
    if (EST_("mkdir")) return fait_mkdir(ac, av);
    if (EST_("ln")) return fait_ln(ac, av);
    if (EST_("readlink")) return fait_readlink(ac, av);
    if (EST_("realpath")) return fait_realpath(ac, av);
    if (EST_("timeout")) return fait_timeout(ac, av);
    if (EST_("gettext")) return fait_gettext(ac, av, 0);
    if (EST_("ngettext")) return fait_gettext(ac, av, 1);
    if (EST_("msgfmt")) return fait_msgfmt(ac, av);
    if (EST_("xgettext")) return fait_xgettext(ac, av);
    if (EST_("du")) {
        static const char *u = "du [-a|-s] [-kx] [-H|-L] [fichier...]";
        int i = 1;
        for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
            if (!strcmp(av[i], "--")) { i++; break; }
            for (char *o = av[i] + 1; *o; o++) {
                if (*o == 's') du_resume = 1; else if (*o == 'a') du_tout = 1; else if (*o == 'k') du_kilo = 1;
                else if (*o == 'x') du_meme = 1; else if (*o == 'H') parc_suivre = 1; else if (*o == 'L') parc_suivre = 2;
                else return usage(u);
            }
        }
        if (du_resume && du_tout) return usage(u);
        if (i == ac) du_de(".", 0, 0);
        for (; i < ac; i++) du_de(av[i], 0, 0);
        return erreur;
    }
    if (EST_("tee")) {
        static const char *u = "tee [-ai] [fichier...]";
        int i = 1, a = 0, n = 0, f[32];
        for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
            if (!strcmp(av[i], "--")) { i++; break; }
            for (char *o = av[i] + 1; *o; o++) {
                if (*o == 'a') a = 1; else if (*o == 'i') signal(SIGINT, SIG_IGN); else return usage(u);
            }
        }
        for (; i < ac && n < 32; i++) {
            f[n] = open(av[i], O_WRONLY | O_CREAT | (a ? O_APPEND : O_TRUNC), 0666);
            if (f[n] < 0) echec(av[i]); else n++;
        }
        char b[4096]; ssize_t r;
        while ((r = read(0, b, sizeof b)) > 0) {
            if (write(1, b, r) != r) echec("tee");
            for (int k = 0; k < n; k++) if (write(f[k], b, r) != r) echec("tee");
        }
        if (r < 0) echec("tee");
        return erreur;
    }
    if (EST_("seq")) {
        long a = ac > 2 ? atol(av[1]) : 1, p = ac > 3 ? atol(av[2]) : 1, z = ac > 1 ? atol(av[ac - 1]) : 0;
        if (ac < 2 || !p) return 2;
        for (long k = a; p > 0 ? k <= z : k >= z; k += p) printf("%ld\n", k);
        return 0;
    }
    if (EST_("basename") && ac > 1) {
        char *p = av[1]; size_t n = strlen(p);
        while (n > 1 && p[n - 1] == '/') p[--n] = 0;
        char *b = strrchr(p, '/'); b = b && b[1] ? b + 1 : p;
        size_t l = strlen(b), s = ac > 2 ? strlen(av[2]) : 0;
        if (s && s < l && !strcmp(b + l - s, av[2])) b[l - s] = 0;
        puts(b);
        return 0;
    }
    if (EST_("dirname") && ac > 1) {
        char *p = av[1]; size_t n = strlen(p);
        while (n > 1 && p[n - 1] == '/') p[--n] = 0;
        char *b = strrchr(p, '/');
        if (!b) { puts("."); return 0; }
        while (b > p && *b == '/') b--;
        b[1] = 0; puts(p);
        return 0;
    }
    if (EST_("yes")) { for (;;) if (puts(ac > 1 ? av[1] : "y") == EOF || ferror(stdout)) return 1; }
    if (EST_("which")) {
        int r = 0;
        for (int i = 1; i < ac; i++) { char p[PATH_MAX]; snprintf(p, sizeof p, "/bin/%s", av[i]); if (!access(p, X_OK)) puts(p); else r = 1; }
        return r;
    }
    if (EST_("comm")) return fait_comm(ac, av);
    if (EST_("join")) return fait_join(ac, av);
    if (EST_("paste")) return fait_paste(ac, av);
    if (EST_("split")) return fait_split(ac, av);
    if (EST_("tty")) return fait_tty(ac, av);
    if (EST_("cksum")) return fait_cksum(ac, av);
    if (EST_("dd")) return fait_dd(ac, av);
    if (EST_("diff")) return fait_diff(ac, av);
    if (EST_("ps")) return fait_ps(ac, av);
    if (EST_("ls")) return fait_ls(ac, av);
    if (EST_("cp")) return fait_cp(ac, av);
    if (EST_("rm")) return fait_rm(ac, av);
    if (EST_("mv")) return fait_mv(ac, av);
    if (EST_("fold")) return fait_fold(ac, av);
    if (EST_("cal")) return fait_cal(ac, av);
    if (EST_("nohup")) return fait_nohup(ac, av);
    if (EST_("more")) return fait_more(ac, av);
    if (EST_("stty")) return fait_stty(ac, av);
    if (EST_("logname")) return fait_logname();
    if (EST_("sync")) { sync(); return 0; }
    return -1;
}
