/* ---------- files de messages ---------- */
struct file_msg {
    u32 verrou, evolution;              /* evolution change a chaque envoi et reception */
    long maxmsg, msgsize, nb, lecteurs_en_attente;
    u64 ordre;
    int notif_pid, notif_genre, notif_signo; union sigval notif_valeur; u32 notif_seq;
    mode_t mode;
};
struct message { u64 ordre; u32 prio, longueur; int pris; int rembourrage; char texte[]; };
static struct { struct file_msg *f; size_t taille; int flags; } files[MQ_OPEN_MAX];
static size_t pas(long msgsize) { return (sizeof(struct message) + msgsize + 7) & ~7UL; }
static struct message *case_msg(struct file_msg *f, long i) { return (struct message *)((char *)(f + 1) + i * pas(f->msgsize)); }

mqd_t mq_open(const char *nom, int drapeaux, ...)
{
    char c[PATH_MAX];
    int e = nom[0] != '/' ? EINVAL : __nom_objet("/dev/mqueue", nom, c);
    if (e) EN_ERREUR(e);
    if ((drapeaux & O_ACCMODE) == 3) EN_ERREUR(EINVAL);
    int i = 0;
    while (i < MQ_OPEN_MAX && files[i].f) i++;
    if (i == MQ_OPEN_MAX) EN_ERREUR(EMFILE);
    mode_t mode = 0; struct mq_attr *a = NULL;
    if (drapeaux & O_CREAT) {
        va_list v; va_start(v, drapeaux); mode = va_arg(v, int); a = va_arg(v, struct mq_attr *); va_end(v);
        long maxmsg = a ? a->mq_maxmsg : 10, msgsize = a ? a->mq_msgsize : 8192;
        if (access(c, F_OK)) {
            if (maxmsg <= 0 || msgsize <= 0 || maxmsg > 0x10000 || msgsize > 0x100000) EN_ERREUR(EINVAL);
            size_t taille = sizeof(struct file_msg) + maxmsg * pas(msgsize);
            if (taille > 2 * 1024 * 1024) EN_ERREUR(ENOSPC);
            char t[PATH_MAX]; snprintf(t, sizeof t, "/dev/mqueue/.%d", (int)getpid());
            struct file_msg h; memset(&h, 0, sizeof h); h.maxmsg = maxmsg; h.msgsize = msgsize; h.mode = mode;
            int f = open(t, O_WRONLY | O_CREAT | O_TRUNC, mode | 0600);
            if (f < 0) return -1;
            write(f, &h, sizeof h); ftruncate(f, taille); close(f);
            int lie = link(t, c), err = errno;
            unlink(t);
            if (lie && (err != EEXIST || (drapeaux & O_EXCL))) EN_ERREUR(err);
        } else if (drapeaux & O_EXCL) EN_ERREUR(EEXIST);
    }
    int f = open(c, O_RDWR);
    if (f < 0) return -1;
    struct stat st; fstat(f, &st);
    void *m = mmap(NULL, st.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0);
    close(f);
    if (m == MAP_FAILED) return -1;
    files[i].f = m; files[i].taille = st.st_size; files[i].flags = drapeaux;
    return i;
}
