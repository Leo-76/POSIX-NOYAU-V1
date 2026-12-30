/* copie source but : recopie un fichier avec open, read, write et fstat */
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int ac, char **av)
{
    char tampon[4096];
    struct stat s;
    ssize_t n;
    long total = 0;
    if (ac != 3) { fprintf(stderr, "usage: copie source but\n"); return 2; }
    int entree = open(av[1], O_RDONLY);
    if (entree < 0 || fstat(entree, &s)) { perror(av[1]); return 1; }
    int sortie = open(av[2], O_WRONLY | O_CREAT | O_TRUNC, s.st_mode & 0777);
    if (sortie < 0) { perror(av[2]); return 1; }
    while ((n = read(entree, tampon, sizeof tampon)) > 0) {
        for (ssize_t fait = 0, k; fait < n; fait += k)
            if ((k = write(sortie, tampon + fait, n - fait)) < 0) { perror(av[2]); return 1; }
        total += n;
    }
    if (n < 0) { perror(av[1]); return 1; }
    if (close(sortie)) { perror(av[2]); return 1; }
    close(entree);
    printf("%ld octets copies\n", total);
    return 0;
}
