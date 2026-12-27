/* Initialisation : memoire, interruptions, horloge, systeme de fichiers, premier processus */
#include "k.h"
u64 tics, heure_frac; time_t heure_boot;
extern u64 vecteurs[]; extern char fin_noyau[];
struct binaire { const char *nom; const u8 *debut, *fin; };
extern const struct binaire binaires[];

struct tss { u32 r0; u64 rsp[3]; u64 r1; u64 ist[7]; u64 r2; u16 r3, iomap; } __attribute__((packed));
static struct tss tss;
static u64 gdt[7] = { 0, 0x00AF9A000000FFFF, 0x00CF92000000FFFF, 0x00AFFA000000FFFF, 0x00CFF2000000FFFF, 0, 0 };
struct porte { u16 bas, sel; u8 ist, type; u16 milieu; u32 haut, zero; };
static struct porte idt[256];
void tss_pile(u64 sp) { tss.rsp[0] = sp; }

static void porte(int n, u64 h, int dpl)
{
    idt[n] = (struct porte){ h & 0xFFFF, 0x08, 0, 0x8E | (dpl << 5), (h >> 16) & 0xFFFF, h >> 32, 0 };
}
static void tables_init(void)
{
    u64 b = (u64)&tss;
    tss.iomap = sizeof tss;
    gdt[5] = (sizeof tss - 1) | ((b & 0xFFFFFF) << 16) | (0x89UL << 40) | (((b >> 24) & 0xFF) << 56);
    gdt[6] = b >> 32;
    struct { u16 l; u64 a; } __attribute__((packed)) g = { sizeof gdt - 1, (u64)gdt }, i = { sizeof idt - 1, (u64)idt };
    for (int n = 0; n < 48; n++) porte(n, vecteurs[n], 0);
    porte(128, vecteurs[48], 3);
    __asm__ volatile("lgdt %0; lidt %1; ltr %w2" :: "m"(g), "m"(i), "r"((u16)0x28));
}
static void pic_pit_init(void)
{
    outb(0x20, 0x11); outb(0xA0, 0x11); outb(0x21, 32); outb(0xA1, 40);
    outb(0x21, 4); outb(0xA1, 2); outb(0x21, 1); outb(0xA1, 1);
    outb(0x21, ~0x13); outb(0xA1, 0xFF);                 /* IRQ 0 (horloge), 1 (clavier), 4 (serie) */
    u16 d = 1193182 / HZ;
    outb(0x43, 0x36); outb(0x40, d & 255); outb(0x40, d >> 8);
    /* Un octet arrive avant ce point (relachement d'Entree apres le menu) resterait dans le
       controleur, qui ne signalerait plus aucune touche : on vide les tampons. */
    clavier_irq(); serie_irq();
}
static u8 cmos(u8 r) { outb(0x70, r); return inb(0x71); }
static int bcd(u8 v) { return (v >> 4) * 10 + (v & 15); }
time_t horloge_rtc(void)
{
    while (cmos(10) & 0x80) { }
    int s = bcd(cmos(0)), mi = bcd(cmos(2)), h = bcd(cmos(4)), j = bcd(cmos(7)), mo = bcd(cmos(8)), a = 2000 + bcd(cmos(9));
    /* jours depuis 1970 (calendrier gregorien) */
    int y = a - (mo <= 2), era = y / 400, yoe = y - era * 400;
    int doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + j - 1;
    long jours = era * 146097L + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
    return jours * 86400 + h * 3600 + mi * 60 + s;
}

void trap(struct cadre *c)
{
    int user = (c->cs & 3) == 3;
    if (c->vec == 128) syscall(c);
    else if (c->vec >= 32) {
        if (c->vec >= 40) outb(0xA0, 0x20);
        outb(0x20, 0x20);
        if (c->vec == 32) {
            tics++;
            if (cur) { if (user) cur->utime++; else cur->stime++; moi->temps++; }
            for (int i = 0; i < NPROC; i++) {
                struct proc *p = &procs[i];
                if (p->etat == LIBRE) continue;
                if (p->alarme && tics >= p->alarme) { p->alarme = 0; signal_envoie(p, SIGALRM); }
                temps_tic(p);
            }
            for (int i = 0; i < NFIL; i++) {
                struct fil *f = &fils[i];
                if (f->etat == F_DORT && f->reveil && tics >= f->reveil) f->etat = F_PRET, f->canal = NULL;
            }
            serie_irq();
            if (tics % (HZ / 10) == 0) tty_minuteur();
        } else if (c->vec == 33) clavier_irq();
        else if (c->vec == 36) serie_irq();
        if (user) {
            moi->tf = c;
            if (c->vec == 32) preempte();
            signaux_livre(c, -1);
        }
    } else if (user) {
        /* faute du programme : transformee en signal */
        int s = c->vec == 0 || c->vec == 16 || c->vec == 19 ? SIGFPE : c->vec == 6 ? SIGILL : c->vec == 3 || c->vec == 1 ? SIGTRAP : SIGSEGV;
        moi->tf = c;
        if (c->vec == 14) {             /* page absente d'un fichier projete : la charger, ou SIGBUS */
            u64 cr2; __asm__ volatile("mov %%cr2,%0" : "=r"(cr2));
            int r = faute_page(cr2, (c->err & 2) != 0);
            if (r == 1) return;
            if (r < 0) s = SIGBUS;
        }
        if (cur->act[s].sa_handler == SIG_IGN || (moi->bloques & BIT(s))) proc_exit(s);
        moi->pending |= BIT(s);
        signaux_livre(c, -1);
    } else {
        u64 cr2; __asm__ volatile("mov %%cr2,%0" : "=r"(cr2));
        kprintf("\nexception %u rip=%x cr2=%x err=%x\n", c->vec, c->rip, cr2, c->err);
        panique("faute en mode noyau");
    }
}

static void installe(void)
{
    static const char *dirs[] = { "/bin", "/dev", "/tmp", "/etc", "/home", "/home/invite", "/dev/shm", "/dev/mqueue", "/dev/sem", "/var", "/var/log", "/var/run" };
    for (int i = 0; i < (int)(sizeof dirs / sizeof *dirs); i++) fs_mkdir(dirs[i], 0755);
    struct inode *ip;
    namei("/tmp", &ip); ip->mode = S_IFDIR | 01777;
    for (int i = 6; i < 9; i++) { namei(dirs[i], &ip); ip->mode = S_IFDIR | 01777; }
    /* files d'attente de cron : seul root y ecrit, at et crontab sont set-uid */
    static const char *spool[] = { "/var/spool", "/var/spool/cron", "/var/spool/at", "/var/mail" };
    for (int i = 0; i < 4; i++) fs_mkdir(spool[i], i == 1 || i == 2 ? 0700 : 0755);
    namei("/home/invite", &ip); ip->uid = ip->gid = 1000;
    fs_cree("/var/log/messages", S_IFREG | 0622, 0, NULL);
    fs_cree("/dev/console", S_IFCHR | 0666, 1, NULL);
    fs_cree("/dev/tty", S_IFCHR | 0666, RDEV_TTY, NULL);
    fs_cree("/dev/ptmx", S_IFCHR | 0666, RDEV_PTMX, NULL);
    for (int i = 0; i < 8; i++) {                  /* les pseudo-terminaux */
        static char pts[] = "/dev/pts/0";
        if (!i) fs_mkdir("/dev/pts", 0755);
        pts[9] = (char)('0' + i);
        fs_cree(pts, S_IFCHR | 0600, RDEV_ESCLAVE + i, NULL);
    }
    fs_cree("/dev/null", S_IFCHR | 0666, 2, NULL);
    fs_cree("/dev/zero", S_IFCHR | 0666, 3, NULL);
    for (const struct binaire *b = binaires; b->nom; b++) {
        /* un nom complet designe un fichier de donnees : ses dossiers sont crees au passage */
        char p[PATH_MAX] = "/bin/"; strlcpy(p + 5, b->nom, sizeof p - 5);
        int donnees = b->nom[0] == '/';
        if (donnees) {
            strlcpy(p, b->nom, sizeof p);
            for (int i = 1; p[i]; i++) if (p[i] == '/') { p[i] = 0; if (namei(p, &ip)) fs_mkdir(p, 0755); p[i] = '/'; }
        }
        if (fs_cree(p, S_IFREG | (donnees ? 0644 : 0755), 0, &ip) || inode_ecrit(ip, b->debut, 0, b->fin - b->debut) != b->fin - b->debut)
            panique("installation de /bin");
    }
    static const char *utiles = "echo cat ls pwd mkdir rmdir rm mkfifo touch mv ln cp chmod wc head grep env id uname sleep kill free su arret true false "
        "sort uniq cut tr tail nl sed expr find xargs cmp od date du tee seq basename dirname yes which sync chown "
        "chgrp comm join paste split tty cksum dd diff ps "
        "fold cal logname nohup more stty "
        "file pathchk getconf time uuencode uudecode strings tsort expand unexpand asa logger locale mesg printf pr ed pax bc link unlink what csplit compress uncompress zcat df nice renice fuser readlink realpath timeout gettext ngettext msgfmt xgettext tput tabs tic infocmp untic ";
    for (const char *p = utiles; *p; p++) {
        char chemin[PATH_MAX] = "/bin/"; int n = 5;
        while (*p != ' ') chemin[n++] = *p++;
        chemin[n] = 0;
        if (fs_link("/bin/boite", chemin)) panique("liens de /bin");
    }
    if (!namei("/bin/vi", &ip) && (fs_link("/bin/vi", "/bin/ex") || fs_link("/bin/vi", "/bin/view"))) panique("liens de vi");
    /* newgrp, at, batch et crontab changent d'identite : programmes a part, set-uid root */
    if (!namei("/bin/newgrp", &ip)) ip->mode |= S_ISUID;
    if (!namei("/bin/planif", &ip)) {
        ip->mode |= S_ISUID;
        static const char *noms[] = { "/bin/at", "/bin/batch", "/bin/crontab", "/bin/cron" };
        for (int i = 0; i < 4; i++) if (fs_link("/bin/planif", noms[i])) panique("liens de planif");
    }
    static const char passwd[] = "root:x:0:0:root:/:/bin/sh\ninvite:x:1000:1000:invite:/home/invite:/bin/sh\n";
    static const char group[] = "root:x:0:root\ninvite:x:1000:\nutilisateurs:x:100:invite\n";
    fs_cree("/etc/passwd", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, passwd, 0, sizeof passwd - 1);
    static const char hosts[] = "127.0.0.1\tlocalhost\n::1\t\tlocalhost ip6-localhost\n";
    static const char reseaux[] = "loopback\t127\n";
    static const char protocoles[] = "ip\t0\tIP\nicmp\t1\tICMP\ntcp\t6\tTCP\nudp\t17\tUDP\nipv6\t41\tIPv6\n";
    static const char services[] = "echo\t7/tcp\necho\t7/udp\nftp\t21/tcp\nssh\t22/tcp\ntelnet\t23/tcp\nsmtp\t25/tcp\tmail\ndomain\t53/tcp\ndomain\t53/udp\nhttp\t80/tcp\twww\ntalk\t517/udp\n";
    fs_cree("/etc/hosts", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, hosts, 0, sizeof hosts - 1);
    fs_cree("/etc/networks", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, reseaux, 0, sizeof reseaux - 1);
    fs_cree("/etc/protocols", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, protocoles, 0, sizeof protocoles - 1);
    fs_cree("/etc/services", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, services, 0, sizeof services - 1);
    fs_cree("/etc/group", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, group, 0, sizeof group - 1);
    static const char motd[] = "Bienvenue sur POSIX-NOYAU. Essais : essais ; aide : cat /etc/aide\n";
    static const char aide[] = "Commandes : ls /bin\nShell : | < > >> 2> ; && || & $VAR * ? jobs fg bg cd export\nCtrl-C interrompt, Ctrl-Z suspend, Ctrl-D termine.\nClavier PS/2 : AZERTY (F12 QWERTY, F11 AZERTY). arret : eteint QEMU.\n";
    fs_cree("/etc/motd", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, motd, 0, sizeof motd - 1);
    fs_cree("/etc/aide", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, aide, 0, sizeof aide - 1);
}

/* le mot "menu" est-il sur la ligne de commande Multiboot ? a lire avant l'allocateur */
static int menu_demande(u32 magie, const u32 *mbi)
{
    if (magie != 0x2BADB002 || !(mbi[0] & 4)) return 0;
    for (const char *s = (const char *)(u64)mbi[4]; *s; s++)
        if (s[0] == 'm' && s[1] == 'e' && s[2] == 'n' && s[3] == 'u') return 1;
    return 0;
}

void kmain(u32 magie, const u32 *mbi)
{
    tty_init();
    fpu_init();
    if (menu_demande(magie, mbi))
        switch (menu_demarrage()) {
        case 1: clavier_qwerty(); break;
        case 2: outb(0x64, 0xFE); for (;;) __asm__ volatile("hlt");
        case 3: outw(0x604, 0x2000); kprintf("Vous pouvez eteindre la machine.\n"); for (;;) __asm__ volatile("hlt");
        }
    u64 ram = 64UL << 20;
    if (magie == 0x2BADB002 && (mbi[0] & 1)) ram = 0x100000 + (u64)mbi[2] * 1024;
    if (ram > (1UL << 30)) ram = 1UL << 30;
    mm_init((u64)fin_noyau, ram);
    tables_init(); proc_init();
    heure_boot = horloge_rtc();
    fs_init(); installe(); fs_monte_disque(); pic_pit_init();
    kprintf("[noyau] POSIX-NOYAU x86_64 : %u Mo libres, %u processus max\n", pages_libres() / 256, (u64)NPROC);

    struct proc *p = proc_alloue();
    p->pgid = p->sid = p->pid;
    p->cwd = iget(racine); p->umask = 022;
    cur = p;
    moi = fil_alloue(p); moi->tid = p->pid;
    static char *argv[] = { "init", NULL }, *envp[] = { "PATH=/bin", "HOME=/", "LOGNAME=root", "TERM=vt100", NULL };
    if (exec_noyau("/bin/init", argv, envp)) panique("impossible de lancer /bin/init");
    moi->etat = F_PRET;
    vm_noyau(); cur = NULL; moi = NULL;
    ordonnanceur();
}
