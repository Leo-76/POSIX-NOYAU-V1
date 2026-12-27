char *catgets(nl_catd c, int ens, int num, const char *defaut) { (void)c; (void)ens; (void)num; errno = EBADF; return (char *)defaut; }
