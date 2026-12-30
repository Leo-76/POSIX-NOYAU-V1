/* memoire : memoire partagee nommee (shm_open) et semaphores entre un pere et son fils */
#include <fcntl.h>
#include <semaphore.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

struct zone { sem_t plein, vide; int valeur; };

int main(void)
{
    const char *nom = "/exemple-memoire";
    int fd = shm_open(nom, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd < 0) { perror("shm_open"); return 1; }
    shm_unlink(nom);                            /* le descripteur suffit : rien ne reste apres nous */
    if (ftruncate(fd, sizeof(struct zone))) { perror("ftruncate"); return 1; }
    struct zone *z = mmap(NULL, sizeof *z, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (z == MAP_FAILED) { perror("mmap"); return 1; }
    if (sem_init(&z->plein, 1, 0) || sem_init(&z->vide, 1, 1)) { perror("sem_init"); return 1; }
    pid_t fils = fork();
    if (fils < 0) { perror("fork"); return 1; }
    if (!fils) {
        for (int i = 1; i <= 10; i++) {
            sem_wait(&z->vide);
            z->valeur = i * i;
            sem_post(&z->plein);
        }
        _exit(0);
    }
    int total = 0;
    for (int i = 0; i < 10; i++) {
        sem_wait(&z->plein);
        total += z->valeur;
        sem_post(&z->vide);
    }
    waitpid(fils, NULL, 0);
    printf("somme des carres = %d\n", total);
    munmap(z, sizeof *z);
    return total != 385;
}
