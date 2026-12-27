/* ---------- signaux ---------- */
static void recu(int s) { en_attente |= 1 << s; }
static int signal_hote(int s) { return s == V7_SIGINT ? SIGINT : s == V7_SIGQUIT ? SIGQUIT : s == 1 ? SIGHUP : s == 13 ? SIGPIPE : s == 14 ? SIGALRM : s == 15 ? SIGTERM : 0; }
static void installe(int s, u16 g)
{
    int h = signal_hote(s);
    gestionnaire[s] = g;
    if (!h) return;
    struct sigaction a;
    memset(&a, 0, sizeof a);              /* pas de SA_RESTART : read() doit être interrompu */
    a.sa_handler = g & 1 ? SIG_IGN : g ? recu : SIG_DFL;
    sigaction(h, &a, NULL);
}
static void empile_signal(int s)
{
    u16 g = gestionnaire[s];
    if (g & 1) return;
    if (!g) {
        if (s == V7_SIGSEGV) fprintf(stderr, "Memory fault (pc=%06o)\n", r[7]);
        if (s == V7_SIGILL) fprintf(stderr, "Illegal instruction (pc=%06o)\n", r[7]);
        _exit(128 + s);
    }
    u16 psw = N << 3 | Z << 2 | V << 1 | C;
    r[6] -= 2; ecrit_d(r[6], psw);
    r[6] -= 2; ecrit_d(r[6], r[7]);
    r[7] = g;
    if (s != V7_SIGILL && s != V7_SIGTRAP) installe(s, 0);
}

/* ---------- conversions ---------- */
static void long_pdp(u16 a, u32 v) { ecrit_d(a, v >> 16); ecrit_d(a + 2, v & 0xFFFF); }   /* fort puis faible */
static void range_stat(u16 a, const struct stat *s, int dossier)
{
    mode_t m = s->st_mode;
    if (dossier) m = (m & 07777) | S_IFDIR;
    ecrit_d(a, 0); ecrit_d(a + 2, (u16)s->st_ino | !(u16)s->st_ino); ecrit_d(a + 4, m);
    ecrit_d(a + 6, s->st_nlink); ecrit_d(a + 8, 0); ecrit_d(a + 10, 0);
    long_pdp(a + 12, (u32)s->st_rdev); long_pdp(a + 12, 0);
    ecrit_d(a + 12, 0);                                       /* rdev */
    long_pdp(a + 14, (u32)s->st_size);
    long_pdp(a + 18, (u32)s->st_atime); long_pdp(a + 22, (u32)s->st_mtime); long_pdp(a + 26, (u32)s->st_ctime);
}
/* V7 lit un dossier comme un fichier d'entrées de 16 octets (inode, nom de 14) */
static int ouvre_dossier(const char *p)
{
    DIR *d = opendir(p);
    FILE *t = tmpfile();
    if (!d || !t) return -1;
    struct dirent *e;
    while ((e = readdir(d))) {
        u8 ent[16] = { 0 };
        u16 ino = (u16)e->d_ino | !(u16)e->d_ino;
        ent[0] = ino & 0xFF; ent[1] = ino >> 8;
        strncpy((char *)ent + 2, e->d_name, 14);
        fwrite(ent, 1, 16, t);
    }
    closedir(d);
    fflush(t);
    int fd = dup(fileno(t));
    fclose(t);
    lseek(fd, 0, SEEK_SET);
    return fd;
}
static int lit_liste(u16 a, char ***liste)
{
    static char zone[2][65536];
    static char *ptr[2][128];
    static int quelle;
    int q = quelle ^= 1, n = 0;
    char *z = zone[q];
    for (; a && lit_d(a) && n < 127; a += 2, n++) {
        u16 s = lit_d(a);
        ptr[q][n] = z;
        while (mem_d[s] && z < zone[q] + sizeof zone[q] - 2) *z++ = mem_d[s++];
        *z++ = 0;
    }
    *liste = ptr[q];
    return n;
}

/* ---------- appels système ---------- */
/* nombre total d'arguments et, parmi eux, ceux passés dans r0 puis r1 (sysent.c de V7) */
static const u8 NARG[64] = { [1] = 1, [3] = 3, 3, 2, 1, 0, 2, 2, 1, 2, 1, 0, 3, 2, 3, 1, 2, 4, 0, 3, 1, 1, 0, 2, 4, 1, 2, 0, 2,
                             2, 2, 2, 1, 1, 0, 2, 0, 0, 1, 2, 0, 1, 4, 0, 1, 0, 2, [51] = 1, 3, 1, 3, [56] = 4, [59] = 3, 1, 1 };
static const u8 NREG[64] = { [1] = 1, [3] = 1, 1, [6] = 1, [19] = 1, [23] = 1, [25] = 2, 1, 1, 1, [31] = 1, 1, [34] = 1, [37] = 1, [41] = 2, [46] = 1 };

void appel_systeme(int num)
{
    u16 a[6] = { 0 };
    u16 adr = 0; int indirect = num == 0;
    if (indirect) {                                   /* l'instruction TRAP est dans les données */
        adr = lit_d(r[7]); if (separes) adr = mem_i[r[7]] | mem_i[(u16)(r[7] + 1)] << 8;
        r[7] += 2;
        num = lit_d(adr) & 077;
        adr += 2;
    }
    for (int i = 0; i < NARG[num]; i++) {
        if (i < NREG[num]) a[i] = r[i];
        else if (indirect) { a[i] = lit_d(adr); adr += 2; }
        else { const u8 *m = separes ? mem_i : mem_d; a[i] = m[r[7]] | m[(u16)(r[7] + 1)] << 8; r[7] += 2; }
    }
    if (trace) fprintf(stderr, "[%d] appel %d (%06o, %06o, %06o)\n", (int)getpid(), num, a[0], a[1], a[2]);

    long res = 0;
    int err = 0, fd = a[0];
    struct stat st;
    errno = 0;
    switch (num) {
    case 1: _exit(a[0] & 0xFF);
    case 2: {                                                   /* fork */
        pid_t p = fork();
        if (p < 0) { err = errno; break; }
        if (p == 0) { res = getppid() & 0x7FFF; }               /* le fils reprend ici */
        else { res = p & 0x7FFF; r[7] += 2; }                   /* le père saute un mot */
        break;
    }
    case 3: case 4: {                                           /* read, write */
        u32 n = a[2];
        if ((u32)a[1] + n > 65536) n = 65536 - a[1];
        if (n) { lit_d(a[1] & ~1); lit_d((a[1] + n - 1) & ~1); }   /* le tampon doit exister */
        res = num == 3 ? read(fd, mem_d + a[1], n) : write(fd, mem_d + a[1], n);
        if (res < 0) err = errno;
        break;
    }
    case 5: case 8: {                                           /* open, creat */
        const char *p = hote(a[0]);
        if (num == 5 && !stat(p, &st) && S_ISDIR(st.st_mode)) res = ouvre_dossier(p);
        else res = num == 5 ? open(p, a[1] & 3) : open(p, O_WRONLY | O_CREAT | O_TRUNC, a[1] & 0777);
        if (res < 0) err = errno;
        else if (res >= 20) { close((int)res); err = EMFILE; }  /* 20 fichiers par processus */
        else est_dossier[res] = num == 5 && S_ISDIR(st.st_mode);
        break;
    }
    case 6: if (close(fd)) err = errno; else est_dossier[fd & 63] = 0; break;
    case 7: {                                                   /* wait */
        int s; pid_t p = wait(&s);
        if (p < 0) { err = errno; break; }
        res = p & 0x7FFF;
        r[1] = WIFEXITED(s) ? WEXITSTATUS(s) << 8 : WTERMSIG(s);
        break;
    }
    case 9:  { const char *x = hote(a[0]), *y = hote(a[1]); if (link(x, y)) err = errno; break; }
    case 10: { const char *p = hote(a[0]); if (stat(p, &st) || (S_ISDIR(st.st_mode) ? rmdir(p) : unlink(p))) err = errno; break; }
    case 11: case 59: {                                         /* exec, exece */
        char chemin[PATH_MAX + 1024], **av, **ev;
        snprintf(chemin, sizeof chemin, "%s", hote(a[0]));
        int ac = lit_liste(a[1], &av), ec = lit_liste(num == 59 ? a[2] : 0, &ev);
        if (stat(chemin, &st)) { err = ENOENT; break; }
        if (!S_ISREG(st.st_mode) || !(st.st_mode & 0111)) { err = EACCES; break; }
        err = charge(chemin, ac, av, ec, ev);
        if (err) break;
        for (int s = 1; s < 16; s++) if (gestionnaire[s] && !(gestionnaire[s] & 1)) installe(s, 0);
        return;                                                 /* nouveau programme */
    }
    case 12: {
        char v7[1024], n[1024]; int i = 0;
        while (i < 1023 && mem_d[(u16)(a[0] + i)]) { v7[i] = mem_d[(u16)(a[0] + i)]; i++; }
        v7[i] = 0;
        normalise(v7, n);
        if (stat(hote(a[0]), &st)) err = ENOENT;
        else if (!S_ISDIR(st.st_mode)) err = ENOTDIR;
        else strcpy(ici, n);
        break;
    }
    case 13: { u32 t = (u32)time(NULL); res = t >> 16; r[1] = (u16)t; break; }
    case 15: if (chmod(hote(a[0]), a[1] & 0777)) err = errno; break;
    case 16: break;                                             /* chown : sans effet */
    case 17: if (a[0] >= pile_bas) err = ENOMEM; else brk_haut = (a[0] + 63) & ~63u; break;
    case 18: if (stat(hote(a[0]), &st)) err = errno; else range_stat(a[1], &st, 0); break;
    case 28: if (fstat(fd, &st)) err = errno; else range_stat(a[1], &st, est_dossier[fd & 63]); break;
    case 19: {                                                  /* lseek : déplacement sur 32 bits */
        off_t d = (int32_t)((u32)a[1] << 16 | a[2]);
        off_t p = lseek(fd, d, a[3]);
        if (p < 0) err = errno; else { res = (p >> 16) & 0xFFFF; r[1] = (u16)p; }
        break;
    }
    case 20: res = getpid() & 0x7FFF; break;
    case 23: case 46: case 34: case 36: break;                  /* setuid, setgid, nice, sync */
    case 24: res = 0; r[1] = 0; break;                          /* on est « root » en V7 */
    case 47: res = 0; r[1] = 0; break;
    case 27: res = alarm(a[0]); break;
    case 29: pause(); err = EINTR; break;
    case 30: { struct utimbuf u = { (time_t)((u32)lit_d(a[1]) << 16 | lit_d(a[1] + 2)), (time_t)((u32)lit_d(a[1] + 4) << 16 | lit_d(a[1] + 6)) };
               if (utime(hote(a[0]), &u)) err = errno; break; }
    case 31: if (!isatty(fd)) err = ENOTTY; break;              /* stty */
    case 32: case 54: {                                         /* gtty, ioctl */
        u16 buf = num == 32 ? a[1] : a[2];
        if (!isatty(fd)) { err = ENOTTY; break; }
        if (num == 32 || a[1] == (('t' << 8) | 8)) { ecrit_d(buf, 13 | 13 << 8); ecrit_d(buf + 2, '#' | '@' << 8); ecrit_d(buf + 4, 030); }
        break;
    }
    case 33: if (access(hote(a[0]), a[1] & 7)) err = errno; break;
    case 35: { long_pdp(a[0], (u32)time(NULL)); ecrit_d(a[0] + 4, 0); ecrit_d(a[0] + 6, 0); ecrit_d(a[0] + 8, 0); break; }
    case 37: {                                                  /* kill (pid dans r0) */
        int h = signal_hote(a[1]); if (a[1] == 9) h = SIGKILL;
        if (!h || (int16_t)a[0] <= 0) { err = EINVAL; break; }
        if ((getpid() & 0x7FFF) == a[0]) { if (kill(getpid(), h)) err = errno; }
        else if (kill((pid_t)a[0], h)) err = errno;
        break;
    }
    case 41: {                                                  /* dup ; bit 0100 : dup2 */
        int src = a[0] & 077;
        res = a[0] & 0100 ? dup2(src, a[1]) : dup(src);
        if (res < 0) err = errno; else est_dossier[res & 63] = est_dossier[src & 63];
        break;
    }
    case 42: { int p[2]; if (pipe(p)) err = errno; else { res = p[0]; r[1] = p[1]; } break; }
    case 43: { struct tms t; times(&t); long_pdp(a[0], t.tms_utime); long_pdp(a[0] + 4, t.tms_stime);
               long_pdp(a[0] + 8, t.tms_cutime); long_pdp(a[0] + 12, t.tms_cstime); break; }
    case 48: {                                                  /* signal */
        int s = a[0];
        if (s < 1 || s > 15 || s == 9) { err = EINVAL; break; }
        res = gestionnaire[s]; installe(s, a[1]); break;
    }
    case 60: res = umask(a[0] & 0777); break;
    default: err = EINVAL; break;
    }
    if (err) { C = 1; r[0] = err == EAGAIN ? 11 : (u16)err; }
    else     { C = 0; r[0] = (u16)res; }
}
