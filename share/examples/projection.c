/* projection fichier : met en majuscules un fichier a travers mmap, sans read ni write */
#include <ctype.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int ac, char **av)
{
    struct stat s;
    if (ac != 2) { fprintf(stderr, "usage: projection fichier\n"); return 2; }
    int fd = open(av[1], O_RDWR);
    if (fd < 0 || fstat(fd, &s)) { perror(av[1]); return 1; }
    if (!s.st_size) { fprintf(stderr, "projection: fichier vide\n"); return 1; }
    unsigned char *p = mmap(NULL, s.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) { perror("mmap"); return 1; }
    close(fd);
    long n = 0;
    for (off_t i = 0; i < s.st_size; i++)
        if (islower(p[i])) { p[i] = toupper(p[i]); n++; }
    if (msync(p, s.st_size, MS_SYNC)) { perror("msync"); return 1; }
    munmap(p, s.st_size);
    printf("%ld lettres changees\n", n);
    return 0;
}
