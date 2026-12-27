/* rend les blocs au-dela de la taille */
void disque_tronque(struct inode *ip, u64 taille)
{
    int n = numero(ip), change = 0;
    if (!indirects[n]) return;
    for (u64 p = (taille + PAGE - 1) / PAGE; p < 512; p++) if (indirects[n][p]) marque(indirects[n][p], 0), indirects[n][p] = 0, change = 1;
    if (change) ecrit(table[n].indirect, indirects[n]);
}
