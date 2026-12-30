/* lance commande [arguments] : fork, execvp, waitpid, et dit comment la commande s'est terminee */
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int ac, char **av)
{
    if (ac < 2) { fprintf(stderr, "usage: lance commande [arguments]\n"); return 2; }
    pid_t fils = fork();
    if (fils < 0) { perror("fork"); return 1; }
    if (!fils) {
        execvp(av[1], av + 1);
        perror(av[1]);
        _exit(127);
    }
    int etat;
    if (waitpid(fils, &etat, 0) != fils) { perror("waitpid"); return 1; }
    if (WIFEXITED(etat)) printf("termine avec le code %d\n", WEXITSTATUS(etat));
    else if (WIFSIGNALED(etat)) printf("arrete par le signal %d\n", WTERMSIG(etat));
    return 0;
}
