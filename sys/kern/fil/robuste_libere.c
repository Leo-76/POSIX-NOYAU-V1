/* un fil disparait en tenant des mutex robustes : les liberer et le signaler au suivant */
void robuste_libere(struct fil *f)
{
    u64 tete = f->robuste, adr;
    f->robuste = 0;
    if (!tete || copyin(&adr, tete, 8)) return;
    for (int i = 0; adr && i < 256; i++) {
        struct maillon_robuste m;
        if (adr % 8 || copyin(&m, adr, sizeof m) || !user_ok(adr, sizeof m, 1)) break;
        u64 mot = adr - (u32)m.ecart;
        if (mot % 4 || !user_ok(mot, 4, 1)) break;
        ((struct maillon_robuste *)adr)->mort = 1;
        *(u32 *)mot = 0;
        reveiller_n((void *)vm_phys(cur->pml4, mot, 0), 1);
        adr = m.suiv;
    }
}
