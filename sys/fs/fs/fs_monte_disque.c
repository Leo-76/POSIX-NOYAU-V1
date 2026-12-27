void fs_monte_disque(void)
{
    if (fs_mkdir("/disque", 0755) || namei("/disque", &point_montage)) return;
    racine_disque = disque_monte();
    if (racine_disque) iget(racine_disque), iget(point_montage);
}
