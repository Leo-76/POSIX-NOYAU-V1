int fstatvfs(int fd, struct statvfs *s)
{
    struct stat st;
    if (fstat(fd, &st)) return -1;
    return statvfs(st.st_dev == 2 ? "/disque" : "/", s);     /* deux systemes seulement : memoire et disque */
}
