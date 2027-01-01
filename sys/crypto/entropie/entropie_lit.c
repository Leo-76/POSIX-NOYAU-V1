/* 32 octets au plus par tour ; -EAGAIN tant qu'il n'y a pas eu assez d'evenements d'entree */
long entropie_lit(void *d, u64 n)
{
    static u64 compteur;
    if (nb_entrees < SEUIL) return -EAGAIN;
    for (u64 fait = 0; fait < n; fait += SHA256_TAILLE) {
        struct sha256 s = bassin;
        unsigned char graine[SHA256_TAILLE], sortie[SHA256_TAILLE];
        u64 e[2] = { tsc(), ++compteur };
        sha256_ajoute(&s, reserve, sizeof reserve);
        sha256_ajoute(&s, e, sizeof e);
        sha256_fin(&s, graine);
        /* la reserve et la sortie viennent de la graine par deux calculs distincts */
        sha256_debut(&s); sha256_ajoute(&s, "r", 1); sha256_ajoute(&s, graine, sizeof graine); sha256_fin(&s, reserve);
        sha256_debut(&s); sha256_ajoute(&s, "s", 1); sha256_ajoute(&s, graine, sizeof graine); sha256_fin(&s, sortie);
        memcpy((u8 *)d + fait, sortie, n - fait < SHA256_TAILLE ? n - fait : SHA256_TAILLE);
        memset(graine, 0, sizeof graine); memset(sortie, 0, sizeof sortie);
    }
    return 0;
}
