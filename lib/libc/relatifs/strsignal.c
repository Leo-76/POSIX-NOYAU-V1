/* ---------- messages de signaux ---------- */
char *strsignal(int s)
{
    static const char *const noms[] = { 0, "deconnexion", "interruption", "abandon au clavier", "instruction illegale", "trace",
        "arret anormal", "erreur de bus", "erreur arithmetique", "tue", "signal utilisateur 1", "violation de memoire",
        "signal utilisateur 2", "tube brise", "reveil", "termine", 0, "fils termine", "reprise", "arrete", "arret au clavier",
        "lecture en arriere-plan", "ecriture en arriere-plan", "donnee urgente", "temps de calcul depasse", "fichier trop gros",
        "minuteur virtuel", "profilage", "taille de fenetre", "entree-sortie", "alimentation", "appel systeme incorrect" };
    static char autre[32];
    if (s > 0 && s < (int)(sizeof noms / sizeof *noms) && noms[s]) return (char *)noms[s];
    snprintf(autre, sizeof autre, "signal %d", s);
    return autre;
}
