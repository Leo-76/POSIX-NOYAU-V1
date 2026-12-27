/* ---------- dossiers ---------- */
long telldir(DIR *d) { return lseek(d->fd, 0, SEEK_CUR); }
