static int reclame(Objet **objets, int n, const char *nom)
{
    Global *g = cherche_global(nom, 0);
    if (g && g->e) return 0;
    if (!strcmp(nom, "main")) return 1;
    for (int i = 0; i < n; i++)
        for (long k = 1; k < objets[i]->nsym; k++) {
            Esym *x = &objets[i]->sym[k];
            if (x->info >> 4 == 1 && !x->shndx && !strcmp(objets[i]->str + x->name, nom)) return 1;
        }
    return 0;
}
/* la section et le deplacement que designe un symbole ; 0 s'il n'est defini nulle part */
static Section *resout(Objet *o, long i, unsigned long *val, int *absent)
{
    Esym *x = &o->sym[i];
    *absent = 0;
    if (x->info >> 4) {
        Global *g = cherche_global(o->str + x->name, 0);
        if (!g || !g->e) { *absent = x->info >> 4 != 2; return NULL; }
        o = g->o; x = g->e;
    }
    *val = x->value;
    if (x->shndx == 0xfff1) return NULL;
    return x->shndx ? &o->s[x->shndx] : NULL;
}
static void lie(Objet **objets, int n, const char *sortie)
{
    Global *g = cherche_global("_start", 0);
    if (!g || !g->e) erreur_en(NULL, 0, "bibliotheque sans _start");
    /* ne garder que les sections atteintes depuis le point d'entree */
    int cap = 0;
    for (int i = 0; i < n; i++) cap += objets[i]->ns;
    struct { Objet *o; Section *s; } *file = zalloc(cap * sizeof *file);
    int tete = 0, queue = 0, manque = 0;
    g->o->s[g->e->shndx].vivante = 1;
    file[queue].o = g->o; file[queue++].s = &g->o->s[g->e->shndx];
    while (tete < queue) {
        Objet *o = file[tete].o;
        Section *s = file[tete++].s;
        for (long k = 0; k < s->nrel; k++) {
            long i = s->rel[k].info >> 32;
            unsigned long v;
            int absent;
            Section *c = resout(o, i, &v, &absent);
            if (absent) { fprintf(stderr, "c17: %s : reference indefinie vers %s\n", o->nom, o->str + o->sym[i].name); manque = 1; }
            if (!c || c->vivante) continue;
            c->vivante = 1;
            Objet *p = NULL;
            for (int q = 0; q < n && !p; q++) if (c >= objets[q]->s && c < objets[q]->s + objets[q]->ns) p = objets[q];
            file[queue].o = p; file[queue++].s = c;
        }
    }
    if (manque) exit(1);
    /* placement : code et constantes, puis donnees, puis zone nulle */
    unsigned long base = 0x40000000UL, a = base;
    Tampon texte = { 0 }, donnees = { 0 };
    unsigned long debut_don = 0, fin_fichier = 0;
    unsigned long tls = 0, tls_fichier = 0, tls_memoire = 0, tls_aligne = 8;
    for (int passe = 0; passe < 4; passe++) {
        if (passe == 2) {
            a = (a + 4095) & ~4095UL; debut_don = a;
            /* le modele des variables de fil : les .tdata d'abord, puis les .tbss, qui ne prennent pas de place */
            for (int zeros = 0; zeros < 2; zeros++)
                for (int i = 0; i < n; i++) for (int k = 0; k < objets[i]->ns; k++) {
                    Section *s = &objets[i]->s[k];
                    if (!s->vivante || !(s->h.flags & 0x400) || (s->h.type == 8) != zeros) continue;
                    unsigned long al = s->h.align ? s->h.align : 1;
                    if (al > tls_aligne) tls_aligne = al;
                    if (!tls) tls = a = (a + 63) & ~63UL;
                    tls_memoire = (tls_memoire + al - 1) & ~(al - 1);
                    s->adresse = tls + tls_memoire; tls_memoire += s->h.size;
                    if (!zeros) { tls_fichier = tls_memoire; a = tls + tls_fichier; }
                }
        }
        for (int i = 0; i < n; i++) for (int k = 0; k < objets[i]->ns; k++) {
            Section *s = &objets[i]->s[k];
            if (!s->vivante || !(s->h.flags & 2) || (s->h.flags & 0x400)) continue;
            int genre = s->h.type == 8 ? 3 : s->h.flags & 1 ? 2 : s->h.flags & 4 ? 0 : 1;
            if (genre != passe) continue;
            unsigned long al = s->h.align ? s->h.align : 1;
            a = (a + al - 1) & ~(al - 1);
            s->adresse = a; a += s->h.size;
        }
        if (passe == 2) fin_fichier = a;
        if (passe == 1) texte.n = a - base;
    }
    size_t lt = texte.n;
    texte.n = 0;
    octets(&texte, NULL, lt);
    octets(&donnees, NULL, fin_fichier - debut_don);
    for (int i = 0; i < n; i++) for (int k = 0; k < objets[i]->ns; k++) {
        Section *s = &objets[i]->s[k];
        if (!s->vivante || !(s->h.flags & 2) || s->h.type == 8) continue;
        unsigned char *d = s->adresse >= debut_don ? donnees.p + (s->adresse - debut_don) : texte.p + (s->adresse - base);
        memcpy(d, s->p, s->h.size);
        for (long r = 0; r < s->nrel; r++) {
            Rela *x = &s->rel[r];
            unsigned long v = 0, cible = 0;
            int absent, type = x->info & 0xffffffff;
            Section *c = resout(objets[i], x->info >> 32, &v, &absent);
            if (c) cible = c->adresse + v; else cible = v;
            cible += x->addend;
            unsigned long p = s->adresse + x->offset;
            if (type == R_64) memcpy(d + x->offset, &cible, 8);
            else if (type == R_32 || type == R_32S) { unsigned u = cible; memcpy(d + x->offset, &u, 4); }
            else if (type == R_PC32 || type == R_PLT32) { unsigned u = cible - p; memcpy(d + x->offset, &u, 4); }
            else if (type == R_TPOFF32) { unsigned u = cible - tls - ((tls_memoire + tls_aligne - 1) & ~(tls_aligne - 1)); memcpy(d + x->offset, &u, 4); }
            else erreur_en(objets[i]->nom, 0, "relocation non geree : %d", type);
        }
    }
    if (tls_memoire) {
        Global *m = cherche_global("__tls_modele", 0);
        if (!m || !m->e || !m->o->s[m->e->shndx].vivante) erreur_en(NULL, 0, "bibliotheque sans __tls_modele");
        unsigned long modele[4] = { tls, tls_fichier, tls_memoire, tls_aligne };
        memcpy(donnees.p + (m->o->s[m->e->shndx].adresse + m->e->value - debut_don), modele, sizeof modele);
    }
    unsigned long entree = g->o->s[g->e->shndx].adresse + g->e->value;
    Ehdr e = { { 0x7f, 'E', 'L', 'F', 2, 1, 1 }, 2, 62, 1, entree, sizeof e, 0, 0, sizeof e, sizeof(Phdr), 2, 0, 0, 0 };
    unsigned long place_don = 4096 + ((texte.n + 4095) & ~4095UL);
    Phdr ph[2] = { { 1, 5, 4096, base, base, texte.n, texte.n, 4096 }, { 1, 6, place_don, debut_don, debut_don, donnees.n, a - debut_don, 4096 } };
    Tampon o = { 0 };
    octets(&o, &e, sizeof e); octets(&o, ph, sizeof ph);
    octets(&o, NULL, 4096 - o.n);
    octets(&o, texte.p, texte.n);
    octets(&o, NULL, place_don - o.n);
    octets(&o, donnees.p, donnees.n);
    unlink(sortie);
    int f = open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (f < 0 || write(f, o.p, o.n) != (long)o.n || close(f)) { perror(sortie); exit(1); }
}
