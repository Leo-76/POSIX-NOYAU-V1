int fseek(FILE *f, long o, int w)
{
    if (vide(f)) return -1;
    if (!f->ecriture && w == SEEK_CUR && f->retour != EOF) o--;
    abandonne_lecture(f);
    f->ecriture = 0; f->n = f->pos = 0; f->fin = 0;
    return es_deplace(f, o, w) < 0 ? -1 : 0;
}
