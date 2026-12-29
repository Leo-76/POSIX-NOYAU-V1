/* c17 : ecriture des objets ELF et edition des liens */
static unsigned ajoute_chaine(Tampon *t, const char *s) { unsigned o = t->n; octets(t, s, strlen(s) + 1); return o; }

/* l'objet en construction, au format ELF relogeable */
static void ecrit_objet(Tampon *o)
{
    enum { S_NUL, S_TEXT, S_RO, S_DATA, S_BSS, S_TDATA, S_TBSS, S_RTEXT, S_RDATA, S_RTDATA, S_SYM, S_STR, S_SHSTR, S_N };
    static const char *noms[S_N] = { "", ".text", ".rodata", ".data", ".bss", ".tdata", ".tbss", ".rela.text", ".rela.data", ".rela.tdata", ".symtab", ".strtab", ".shstrtab" };
    Tampon str = { 0 }, shstr = { 0 }, sym = { 0 }, rt = { 0 }, rd = { 0 }, rtd = { 0 };
    Shdr sh[S_N] = { { 0 } };
    int *rang = zalloc((nsyms + 1) * sizeof *rang), n = 1, locaux = 1;
    ajoute_chaine(&str, "");
    octets(&sym, NULL, sizeof(Esym));
    for (int global = 0; global < 2; global++) {
        for (int i = 0; i < nsyms; i++) {
            if (!!syms[i].global != global) continue;
            Esym e = { 0 };
            e.name = ajoute_chaine(&str, syms[i].nom);
            e.info = global << 4 | (syms[i].sec == SEC_CODE ? 2 : syms[i].sec == SEC_AUCUNE ? 0 : syms[i].sec >= SEC_TDATA ? 6 : 1);
            e.shndx = syms[i].sec;                      /* SEC_x et S_x coincident */
            e.value = syms[i].valeur; e.size = syms[i].taille;
            octets(&sym, &e, sizeof e);
            rang[i] = n++;
        }
        if (!global) locaux = n;
    }
    for (int s = SEC_CODE; s < NSEC; s++)
        for (int i = 0; i < nrelocs[s]; i++) {
            Reloc *r = &relocs[s][i];
            Rela x = { r->ou, (unsigned long)rang[r->sym] << 32 | r->type, r->ajout };
            octets(s == SEC_CODE ? &rt : s == SEC_DON ? &rd : &rtd, &x, sizeof x);
        }
    Tampon *contenu[S_N] = { NULL, &sec[SEC_CODE], &sec[SEC_RO], &sec[SEC_DON], NULL, &sec[SEC_TDATA], NULL, &rt, &rd, &rtd, &sym, &str, &shstr };
    for (int i = 0; i < S_N; i++) sh[i].name = ajoute_chaine(&shstr, noms[i]);
    octets(o, NULL, sizeof(Ehdr));
    for (int i = 1; i < S_N; i++) {
        aligne(o, 16);
        sh[i].type = i == S_BSS || i == S_TBSS ? 8 : i == S_SYM ? 2 : i == S_STR || i == S_SHSTR ? 3 : i >= S_RTEXT && i <= S_RTDATA ? 4 : 1;
        sh[i].flags = i == S_TEXT ? 6 : i == S_RO ? 2 : i == S_DATA || i == S_BSS ? 3 : i == S_TDATA || i == S_TBSS ? 0x403 : 0;
        sh[i].offset = o->n;
        sh[i].size = i == S_BSS ? (unsigned long)taille_bss : i == S_TBSS ? (unsigned long)taille_tbss : contenu[i]->n;
        sh[i].align = i <= S_TBSS ? 16 : 8;
        if (contenu[i]) octets(o, contenu[i]->p, contenu[i]->n);
    }
    sh[S_RTEXT].link = sh[S_RDATA].link = sh[S_RTDATA].link = S_SYM; sh[S_RTEXT].info = S_TEXT; sh[S_RDATA].info = S_DATA; sh[S_RTDATA].info = S_TDATA;
    sh[S_RTEXT].entsize = sh[S_RDATA].entsize = sh[S_RTDATA].entsize = sizeof(Rela);
    sh[S_SYM].link = S_STR; sh[S_SYM].info = locaux; sh[S_SYM].entsize = sizeof(Esym);
    aligne(o, 16);
    Ehdr e = { { 0x7f, 'E', 'L', 'F', 2, 1, 1 }, 1, 62, 1, 0, 0, o->n, 0, sizeof e, 0, 0, sizeof(Shdr), S_N, S_SHSTR };
    octets(o, sh, sizeof sh);
    memcpy(o->p, &e, sizeof e);
}
