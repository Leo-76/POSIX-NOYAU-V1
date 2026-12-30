/* tube : le pere envoie des mots dans un tube, le fils les fait trier par sort */
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    static const char *mots[] = { "poire", "abricot", "mangue", "cerise" };
    int t[2], etat;
    if (pipe(t)) { perror("pipe"); return 1; }
    pid_t fils = fork();
    if (fils < 0) { perror("fork"); return 1; }
    if (!fils) {
        if (dup2(t[0], 0) < 0) _exit(1);
        close(t[0]);
        close(t[1]);                    /* sinon sort n'aurait jamais de fin de fichier */
        execlp("sort", "sort", (char *)0);
        perror("sort");
        _exit(127);
    }
    close(t[0]);
    for (int i = 0; i < 4; i++)
        if (write(t[1], mots[i], strlen(mots[i])) < 0 || write(t[1], "\n", 1) < 0) { perror("write"); return 1; }
    close(t[1]);
    if (waitpid(fils, &etat, 0) != fils) { perror("waitpid"); return 1; }
    return !(WIFEXITED(etat) && !WEXITSTATUS(etat));
}
