void fs_init(void)
{
    racine = ialloc(S_IFDIR | 0755, 0);
    dir_ajoute(racine, ".", racine); dir_ajoute(racine, "..", racine);
    iget(racine);
}
