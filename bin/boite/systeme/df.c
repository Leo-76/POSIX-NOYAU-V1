/* ---------- df : deux systemes de fichiers au plus, la memoire (/) et le disque (/disque) ---------- */
static int fait_df(int ac, char **av)
{
    int i = 1, ko = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'k') ko = 1; else if (*o != 'P' && *o != 't') return usage("df [-kPt] [fichier...]");
        }
    }
    static const struct { const char *nom, *monte; } fs[2] = { { "memoire", "/" }, { "disque", "/disque" } };
    int voulu[2] = { i >= ac, i >= ac };
    for (; i < ac; i++) {
        struct stat s;
        if (stat(av[i], &s)) echec(av[i]); else voulu[s.st_dev == 2] = 1;
    }
    printf("Filesystem %s Used Available Capacity Mounted on\n", ko ? "1024-blocks" : "512-blocks");
    for (int k = 0; k < 2; k++) {
        struct stat s; struct statvfs v;
        if (!voulu[k] || stat(fs[k].monte, &s) || (k && s.st_dev != 2) || statvfs(fs[k].monte, &v)) continue;
        u64 parbloc = v.f_frsize / (ko ? 1024 : 512), total = v.f_blocks * parbloc, libre = v.f_bavail * parbloc;
        u64 pris = (v.f_blocks - v.f_bfree) * parbloc;
        printf("%s %lu %lu %lu %lu%% %s\n", fs[k].nom, total, pris, libre, pris + libre ? (pris * 100 + pris + libre - 1) / (pris + libre) : 0, fs[k].monte);
    }
    return erreur;
}
