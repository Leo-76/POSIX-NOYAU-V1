/* le mot "menu" est-il sur la ligne de commande Multiboot ? a lire avant l'allocateur */
static int menu_demande(u32 magie, const u32 *mbi)
{
    if (magie != 0x2BADB002 || !(mbi[0] & 4)) return 0;
    for (const char *s = (const char *)(u64)mbi[4]; *s; s++)
        if (s[0] == 'm' && s[1] == 'e' && s[2] == 'n' && s[3] == 'u') return 1;
    return 0;
}

/* les zones libres annoncees par le chargeur, sans le premier Mo ni le noyau, sous la fenetre des
   registres (dev/pci.c). La carte est copiee d'abord : les pages rendues sont ecrites et pourraient
   la recouvrir. Le noyau est charge a 16 Mo : en UEFI, le micrologiciel garde des zones vers 8 Mo. */
#define RAM_MAX 0x3F000000UL
#define NOYAU_DEBUT 0x1000000UL
static void memoire_init(u32 magie, const u32 *mbi)
{
    static struct { u64 debut, fin; } zones[64];
    int n = 0;
    if (magie == 0x2BADB002 && (mbi[0] & (1 << 6))) {
        const u8 *p = (const u8 *)(u64)mbi[12], *f = p + mbi[11];
        for (; p < f && n < 64; p += *(const u32 *)p + 4) {
            u64 d = *(const u64 *)(p + 4), l = *(const u64 *)(p + 12), e = d + l;
            if (*(const u32 *)(p + 20) != 1) continue;
            if (d < 0x100000) d = 0x100000;
            if (e > RAM_MAX) e = RAM_MAX;
            if (e > d) zones[n].debut = d, zones[n++].fin = e;
        }
    }
    if (!n) {
        u64 ram = 64UL << 20;
        if (magie == 0x2BADB002 && (mbi[0] & 1)) ram = 0x100000 + (u64)mbi[2] * 1024;
        zones[n].debut = 0x100000; zones[n++].fin = ram > RAM_MAX ? RAM_MAX : ram;
    }
    u64 noyau_fin = ((u64)fin_noyau + PAGE - 1) & ~(PAGE - 1);
    for (int i = 0; i < n; i++) {
        u64 d = zones[i].debut, e = zones[i].fin, avant = e < NOYAU_DEBUT ? e : NOYAU_DEBUT;
        if (avant >= d + 2 * PAGE) mm_ajoute(d, avant);
        if (d < noyau_fin) d = noyau_fin;
        if (e >= d + 2 * PAGE) mm_ajoute(d, e);
    }
}

void kmain(u32 magie, const u32 *mbi)
{
    ecran_init(magie, mbi);
    tty_init();
    fpu_init();
    int detail = 0, serie = 0, psh = 0;
    if (menu_demande(magie, mbi))
        switch (menu_demarrage()) {
        case 1: psh = 1; break;
        case 2: detail = 1; break;
        case 3: detail = serie = 1; break;
        case 4: outb(0x64, 0xFE); for (;;) __asm__ volatile("hlt");
        }
#define ETAPE(t) do { if (detail) { console_serie_seule = serie; kprintf("[noyau] %s\n", t); console_serie_seule = 0; } } while (0)
    ETAPE("memoire");
    memoire_init(magie, mbi);
    tables_init(); proc_init();
    heure_boot = horloge_rtc();
    ETAPE("fichiers en memoire");
    fs_init();
    ETAPE("installation de /bin");
    installe();
    ETAPE("pilotes");
    pilotes_init();
    ETAPE("disque");
    fs_monte_disque();
    ETAPE("horloge et interruptions");
    pic_pit_init();
#undef ETAPE
    kprintf("[noyau] POSIX-NOYAU x86_64 : %u Mo libres, %u processus max\n", pages_libres() / 256, (u64)NPROC);

    struct proc *p = proc_alloue();
    p->pgid = p->sid = p->pid;
    p->cwd = iget(racine); p->umask = 022;
    strlcpy(p->login, "root", sizeof p->login);
    cur = p;
    moi = fil_alloue(p); moi->tid = p->pid;
    static char *argv[] = { "init", NULL }, *envp[] = { "PATH=/bin", "HOME=/", "LOGNAME=root", "TERM=vt100", NULL, NULL };
    if (psh) envp[4] = "SHELL=/bin/psh";   /* choix du menu : le shell de la console */
    if (exec_noyau("/bin/init", argv, envp)) panique("impossible de lancer /bin/init");
    moi->etat = F_PRET;
    vm_noyau(); cur = NULL; moi = NULL;
    ordonnanceur();
}
