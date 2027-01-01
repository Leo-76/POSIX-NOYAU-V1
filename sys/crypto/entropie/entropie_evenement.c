void entropie_evenement(int source, u8 donnee)
{
    if (!commence) { sha256_debut(&bassin); commence = 1; }
    u64 e[3] = { tsc(), tics, (u64)source << 8 | donnee };
    sha256_ajoute(&bassin, e, sizeof e);
    if (source != ENTROPIE_DISQUE) nb_entrees += nb_entrees < SEUIL;
    else nb_disque += nb_disque < DISQUE_MAX;
}
