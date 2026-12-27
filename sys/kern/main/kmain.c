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
