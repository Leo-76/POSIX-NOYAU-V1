void seekdir(DIR *d, long ou) { lseek(d->fd, ou, SEEK_SET); }
