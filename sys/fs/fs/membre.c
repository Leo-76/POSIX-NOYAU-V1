/* droits d'acces : masque de R_OK/W_OK/X_OK, identite effective */
int membre(u32 gid)
{
    if (cur->egid == gid) return 1;
    for (int i = 0; i < cur->ngroupes; i++) if (cur->groupes[i] == gid) return 1;
    return 0;
}
