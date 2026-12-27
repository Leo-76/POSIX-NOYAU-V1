/* pour statvfs : blocs de 4 Ko de la zone de donnees et inodes */
void disque_etat(u64 *blocs, u64 *libres, u64 *inodes, u64 *inodes_libres)
{
    *blocs = nblocs > BLOC_DONNEES ? nblocs - BLOC_DONNEES : 0; *libres = 0;
    for (u32 b = BLOC_DONNEES; b < nblocs; b++) *libres += !(carte[b / 32768][b % 32768 / 8] & (1 << (b % 8)));
    *inodes = NDISQUE; *inodes_libres = 0;
    for (int n = 0; n < NDISQUE; n++) *inodes_libres += !inode_numero(NRAM + n + 1)->utilise;
}
