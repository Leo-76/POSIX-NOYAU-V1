/* acct : a chaque fin de processus, un enregistrement ajoute au fichier choisi par accton */
#include "k.h"
#include "compta.h"

u64 tics_utilisateur, tics_noyau, tics_repos;
static struct inode *fichier;

/* chemin nul : arret */
long compta_pose(u64 chemin)
{
    struct inode *ip = NULL;
    if (cur->euid) return -EPERM;
    if (chemin) {
        char p[PATH_MAX];
        long r = copyinstr(p, chemin, sizeof p);
        if (r < 0) return r;
        if ((r = namei(p, &ip))) return r;
        if (!S_ISREG(ip->mode)) return -EACCES;
        iget(ip);
    }
    if (fichier) iput(fichier);
    fichier = ip;
    return 0;
}
void compta_note(int statut)
{
    if (!fichier) return;
    struct compta c;
    memset(&c, 0, sizeof c);
    strlcpy(c.nom, cur->nom, sizeof c.nom);
    c.uid = cur->uid;
    c.drapeaux = (cur->sid == cur->pid ? COMPTA_SESSION : 0) | (statut & 0x7f ? COMPTA_SIGNAL : 0);
    c.duree = tics - cur->debut;
    c.debut = maintenant() - (long)(c.duree / HZ);
    c.utime = cur->utime; c.stime = cur->stime;
    inode_ecrit(fichier, &c, fichier->size, sizeof c);
}
void compta_etat(struct etat_machine *e)
{
    memset(e, 0, sizeof *e);
    e->tics = tics;
    e->utilisateur = tics_utilisateur; e->noyau = tics_noyau; e->repos = tics_repos;
    e->lus = secteurs_lus; e->ecrits = secteurs_ecrits;
    for (int i = 0; i < NPROC; i++) e->processus += procs[i].etat != LIBRE;
    for (int i = 0; i < NFIL; i++) e->fils += fils[i].etat != F_LIBRE;
    e->processus_max = NPROC; e->fils_max = NFIL;
    e->fichiers = nb_fichiers(); e->fichiers_max = NFILE;
    e->inodes = fs_nb_inodes(); e->inodes_max = NINODE;
    e->prises = nb_prises(&e->prises_max);
    e->pages_libres = pages_libres(); e->pages = pages_totales();
}
