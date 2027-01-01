/* les fichiers de etc/, incorpores au noyau (sys/tools/incorpore_etc.sh) */
#define ETC(n) extern const char etc_##n[], etc_##n##_fin[];
ETC(passwd) ETC(group) ETC(hosts) ETC(networks) ETC(protocols) ETC(services) ETC(motd) ETC(aide) ETC(shadow) ETC(syslog_conf) ETC(syslogd) ETC(cron) ETC(at_deny) ETC(cron_deny) ETC(resolv_conf) ETC(rc) ETC(ttys) ETC(shells)

/* un nom de plus pour /rescue/rescue ; sans effet sur un noyau qui ne l'incorpore pas */
static void secours(const char *nom)
{
    struct inode *ip;
    if (namei("/rescue/rescue", &ip)) return;
    iput(ip);
    char chemin[PATH_MAX] = "/rescue/"; strlcpy(chemin + 8, nom, sizeof chemin - 8);
    if (fs_link("/rescue/rescue", chemin)) panique("liens de /rescue");
}

static void installe(void)
{
    static const char *dirs[] = { "/bin", "/dev", "/tmp", "/etc", "/home", "/home/invite", "/dev/shm", "/dev/mqueue", "/dev/sem", "/var", "/var/log", "/var/run", "/etc/rc.d" };
    for (int i = 0; i < (int)(sizeof dirs / sizeof *dirs); i++) fs_mkdir(dirs[i], 0755);
    struct inode *ip;
    namei("/tmp", &ip); ip->mode = S_IFDIR | 01777;
    for (int i = 6; i < 9; i++) { namei(dirs[i], &ip); ip->mode = S_IFDIR | 01777; }
    /* files d'attente de cron : seul root y ecrit, at et crontab sont set-uid */
    static const char *spool[] = { "/var/spool", "/var/spool/cron", "/var/spool/at", "/var/mail" };
    for (int i = 0; i < 4; i++) fs_mkdir(spool[i], i == 1 || i == 2 ? 0700 : 0755);
    namei("/home/invite", &ip); ip->uid = ip->gid = 1000;
    fs_cree("/var/log/messages", S_IFREG | 0622, 0, NULL);
    fs_cree("/dev/console", S_IFCHR | 0666, 1, NULL);
    fs_cree("/dev/tty", S_IFCHR | 0666, RDEV_TTY, NULL);
    fs_cree("/dev/ptmx", S_IFCHR | 0666, RDEV_PTMX, NULL);
    for (int i = 0; i < 8; i++) {                  /* les pseudo-terminaux */
        static char pts[] = "/dev/pts/0";
        if (!i) fs_mkdir("/dev/pts", 0755);
        pts[9] = (char)('0' + i);
        fs_cree(pts, S_IFCHR | 0600, RDEV_ESCLAVE + i, NULL);
    }
    fs_cree("/dev/null", S_IFCHR | 0666, 2, NULL);
    fs_cree("/dev/zero", S_IFCHR | 0666, 3, NULL);
    for (const struct binaire *b = binaires; b->nom; b++) {
        /* un nom complet (donnees, ou programme de libexec ou de rescue) : ses dossiers sont crees au passage */
        char p[PATH_MAX] = "/bin/"; strlcpy(p + 5, b->nom, sizeof p - 5);
        int donnees = b->nom[0] == '/';
        if (donnees) {
            strlcpy(p, b->nom, sizeof p);
            for (int i = 1; p[i]; i++) if (p[i] == '/') { p[i] = 0; if (namei(p, &ip)) fs_mkdir(p, 0755); p[i] = '/'; }
        }
        int programme = !(donnees && !(b->fin - b->debut > 2 && b->debut[0] == '#' && b->debut[1] == '!')) || !memcmp(p, "/usr/libexec/", 13) || !memcmp(p, "/rescue/", 8);
        if (fs_cree(p, S_IFREG | (programme ? 0755 : 0644), 0, &ip) || inode_ecrit(ip, b->debut, 0, b->fin - b->debut) != b->fin - b->debut)
            panique("installation de /bin");
    }
    static const char *utiles = "echo cat ls pwd mkdir rmdir rm mkfifo touch mv ln cp chmod wc head grep env id uname sleep kill free arret true false "
        "sort uniq cut tr tail nl sed expr find xargs cmp od date du tee seq basename dirname yes which sync chown "
        "chgrp comm join paste split tty cksum dd diff ps "
        "fold cal logname nohup more stty "
        "file pathchk getconf time uuencode uudecode strings tsort expand unexpand asa logger locale mesg printf pr ed pax bc link unlink what csplit compress uncompress zcat df nice renice fuser readlink realpath timeout gettext ngettext msgfmt xgettext tput tabs tic infocmp untic ";
    for (const char *p = utiles; *p; p++) {
        char chemin[PATH_MAX] = "/bin/"; int n = 5;
        while (*p != ' ') chemin[n++] = *p++;
        chemin[n] = 0;
        if (fs_link("/bin/boite", chemin)) panique("liens de /bin");
        secours(chemin + 5);
    }
    static const char *de_secours = "boite sh disques mkfs mount umount mknod icheck dcheck ncheck clri dump restor ";
    for (const char *p = de_secours; *p; p++) {
        char mot[16]; int n = 0;
        while (*p != ' ') mot[n++] = *p++;
        mot[n] = 0;
        secours(mot);
    }
    static const struct { const char *prog, *noms; } v7[] = {
        { "/bin/outils7", "banner rev col cb look lorder ptx deroff roff nroff factor primes sum size units dc wall write who mail quot calendar cc egrep fgrep tar crypt diff3 graph plot spline typo bas " },
        { "/bin/jeux", "arithmetic moo hangman anagram bj quiz fortune maze bcd ppt fish grotte ttt cubic reversi checkers backgammon chess " },
        { "/bin/disques", "mkfs mount umount mknod icheck dcheck ncheck clri dump restor " },
        { "/bin/compta", "accton sa ac last pstat iostat " },
        { "/bin/texte", "spell tbl eqn troff refer " },
        { "/bin/liaison", "cu uucp uucpd learn " },
        { "/bin/f77", "ratfor " },
        { "/bin/sccs", "admin get delta unget sact prs rmdel val " },
        { "/bin/gzip", "gunzip " } };
    for (int i = 0; i < 9; i++)        /* le noyau d'essai de tests/pts n'a pas ces programmes */
        for (const char *p = namei(v7[i].prog, &ip) ? "" : (iput(ip), v7[i].noms); *p; p++) {
            char chemin[PATH_MAX] = "/bin/"; int n = 5;
            while (*p != ' ') chemin[n++] = *p++;
            chemin[n] = 0;
            if (fs_link(v7[i].prog, chemin)) panique("liens des commandes a plusieurs noms");
        }
    if (!namei("/bin/test", &ip) && fs_link("/bin/test", "/bin/[")) panique("lien de [");
    if (!namei("/bin/vi", &ip) && (fs_link("/bin/vi", "/bin/ex") || fs_link("/bin/vi", "/bin/view"))) panique("liens de vi");
    /* newgrp, at, batch et crontab changent d'identite : programmes a part, set-uid root */
    if (!namei("/bin/newgrp", &ip)) ip->mode |= S_ISUID;
    if (!namei("/bin/passwd", &ip)) ip->mode |= S_ISUID;
    if (!namei("/bin/su", &ip)) ip->mode |= S_ISUID;
    if (!namei("/bin/planif", &ip)) {
        ip->mode |= S_ISUID;
        static const char *noms[] = { "/bin/at", "/bin/batch", "/bin/crontab", "/bin/cron" };
        for (int i = 0; i < 4; i++) if (fs_link("/bin/planif", noms[i])) panique("liens de planif");
    }
    fs_cree("/etc/shadow", S_IFREG | 0600, 0, &ip); inode_ecrit(ip, etc_shadow, 0, etc_shadow_fin - etc_shadow);
    fs_cree("/etc/passwd", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_passwd, 0, etc_passwd_fin - etc_passwd);
    fs_cree("/etc/hosts", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_hosts, 0, etc_hosts_fin - etc_hosts);
    fs_cree("/etc/networks", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_networks, 0, etc_networks_fin - etc_networks);
    fs_cree("/etc/protocols", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_protocols, 0, etc_protocols_fin - etc_protocols);
    fs_cree("/etc/services", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_services, 0, etc_services_fin - etc_services);
    fs_cree("/etc/group", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_group, 0, etc_group_fin - etc_group);
    fs_cree("/etc/motd", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_motd, 0, etc_motd_fin - etc_motd);
    fs_cree("/etc/aide", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_aide, 0, etc_aide_fin - etc_aide);
    fs_cree("/etc/syslog.conf", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_syslog_conf, 0, etc_syslog_conf_fin - etc_syslog_conf);
    fs_cree("/etc/at.deny", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_at_deny, 0, etc_at_deny_fin - etc_at_deny);
    fs_cree("/etc/cron.deny", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_cron_deny, 0, etc_cron_deny_fin - etc_cron_deny);
    fs_cree("/etc/resolv.conf", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_resolv_conf, 0, etc_resolv_conf_fin - etc_resolv_conf);
    fs_cree("/etc/rc", S_IFREG | 0755, 0, &ip); inode_ecrit(ip, etc_rc, 0, etc_rc_fin - etc_rc);
    fs_cree("/etc/ttys", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_ttys, 0, etc_ttys_fin - etc_ttys);
    fs_cree("/etc/shells", S_IFREG | 0644, 0, &ip); inode_ecrit(ip, etc_shells, 0, etc_shells_fin - etc_shells);
    fs_cree("/etc/rc.d/syslogd", S_IFREG | 0755, 0, &ip); inode_ecrit(ip, etc_syslogd, 0, etc_syslogd_fin - etc_syslogd);
    fs_cree("/etc/rc.d/cron", S_IFREG | 0755, 0, &ip); inode_ecrit(ip, etc_cron, 0, etc_cron_fin - etc_cron);
}
