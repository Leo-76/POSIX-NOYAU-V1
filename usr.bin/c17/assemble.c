/* les sources de as, sans son programme principal, derriere une seule fonction */
#define main principal_de_as
#include "../as/as.c"
#include "../as/code.c"
#include "assemble.h"

void assemble_texte(const char *texte, unsigned char **code, long *taille, RelocAsm **relocs, int *nr)
{
    nsections = nsymboles = nrefs = 0;
    memset(compte_local, 0, sizeof compte_local);
    fichier = "assembleur en ligne";
    ligne = 0;
    courante = section(".text", 6, 1);
    for (const char *p = texte; *p; ) {
        const char *q = p;
        for (int dans = 0; *q && *q != '\n' && (dans || *q != ';'); q++) {
            if (*q == '\\' && q[1]) q++;
            else if (*q == '"') dans = !dans;
        }
        char *l = strndup(p, q - p);
        ligne++;
        assemble_ligne(l);
        free(l);
        p = *q ? q + 1 : q;
    }
    if (nsections != 1) erreur("seule la section du code est permise", NULL);
    RelocAsm *r = zone(NULL, (nrefs + 1) * sizeof *r);
    int n = 0;
    for (int i = 0; i < nrefs; i++) {
        Ref *x = &refs[i];
        Symbole *y = &symboles[x->sym];
        ligne = x->ligne;
        if (y->sec >= 0) {          /* une etiquette du texte lui-meme */
            if (x->type != R_PC32 && x->type != R_PLT32) erreur("adresse absolue d'une etiquette locale", y->nom);
            long v = y->valeur + x->ajout - (long)x->ou;
            memcpy(sections[x->sec].t.p + x->ou, &v, 4);
            continue;
        }
        if (strchr(y->nom, '\x02')) erreur("etiquette numerique introuvable", NULL);
        r[n++] = (RelocAsm){ x->ou, x->ajout, x->type, y->nom };
    }
    *code = sections[courante].t.p;
    *taille = sections[courante].t.n;
    *relocs = r;
    *nr = n;
}
