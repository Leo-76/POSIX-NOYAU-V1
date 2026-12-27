/* le mot "menu" est-il sur la ligne de commande Multiboot ? a lire avant l'allocateur */
static int menu_demande(u32 magie, const u32 *mbi)
{
    if (magie != 0x2BADB002 || !(mbi[0] & 4)) return 0;
    for (const char *s = (const char *)(u64)mbi[4]; *s; s++)
        if (s[0] == 'm' && s[1] == 'e' && s[2] == 'n' && s[3] == 'u') return 1;
    return 0;
}

/* les zones libres annoncees par le chargeur, au-dessus du noyau et sous 1 Go. La carte est copiee
   d'abord : les pages rendues sont ecrites et pourraient la recouvrir. */
static void memoire_init(u32 magie, const u32 *mbi)
{
    static struct { u64 debut, fin; } zones[64];
    int n = 0;
    if (magie == 0x2BADB002 && (mbi[0] & (1 << 6))) {
        const u8 *p = (const u8 *)(u64)mbi[12], *f = p + mbi[11];
        for (; p < f && n < 64; p += *(const u32 *)p + 4) {
            u64 d = *(const u64 *)(p + 4), l = *(const u64 *)(p + 12), e = d + l;
            if (*(const u32 *)(p + 20) != 1) continue;
            if (d < (u64)fin_noyau) d = (u64)fin_noyau;
            if (e > (1UL << 30)) e = 1UL << 30;
            if (e > d + 2 * PAGE) zones[n].debut = d, zones[n++].fin = e;
        }
    }
    if (!n) {
        u64 ram = 64UL << 20;
        if (magie == 0x2BADB002 && (mbi[0] & 1)) ram = 0x100000 + (u64)mbi[2] * 1024;
        zones[n].debut = (u64)fin_noyau; zones[n++].fin = ram > (1UL << 30) ? 1UL << 30 : ram;
    }
    for (int i = 0; i < n; i++) mm_ajoute(zones[i].debut, zones[i].fin);
}

void kmain(u32 magie, const u32 *mbi)
{
    ecran_init(magie, mbi);
    tty_init();
    fpu_init();
    if (menu_demande(magie, mbi))
        switch (menu_demarrage()) {
        case 1: clavier_qwerty(); break;
        case 2: outb(0x64, 0xFE); for (;;) __asm__ volatile("hlt");
        case 3: outw(0x604, 0x2000); kprintf("Vous pouvez eteindre la machine.\n"); for (;;) __asm__ volatile("hlt");
        }
    memoire_init(magie, mbi);
    tables_init(); proc_init();
    heure_boot = horloge_rtc();
    fs_init(); installe(); pilotes_init(); fs_monte_disque(); pic_pit_init();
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
