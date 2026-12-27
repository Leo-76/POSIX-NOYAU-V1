struct dirent *readdir(DIR *d) { return S3(getdents, d->fd, &d->d, sizeof d->d) == sizeof d->d ? &d->d : NULL; }
