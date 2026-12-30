/* messages : une file de messages POSIX ; les priorites hautes sortent les premieres */
#include <fcntl.h>
#include <mqueue.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    const char *nom = "/exemple-messages";
    static const char *textes[] = { "ordinaire", "urgent", "important" };
    static const unsigned priorites[] = { 1, 9, 5 };
    struct mq_attr attr = { 0, 4, 64, 0 };
    mq_unlink(nom);
    mqd_t file = mq_open(nom, O_RDWR | O_CREAT | O_EXCL, 0600, &attr);
    if (file == (mqd_t)-1) { perror("mq_open"); return 1; }
    pid_t fils = fork();
    if (fils < 0) { perror("fork"); return 1; }
    if (!fils) {
        for (int i = 0; i < 3; i++)
            if (mq_send(file, textes[i], strlen(textes[i]) + 1, priorites[i])) { perror("mq_send"); _exit(1); }
        _exit(0);
    }
    waitpid(fils, NULL, 0);
    for (int i = 0; i < 3; i++) {
        char t[64];
        unsigned priorite;
        if (mq_receive(file, t, sizeof t, &priorite) < 0) { perror("mq_receive"); return 1; }
        printf("%u %s\n", priorite, t);
    }
    mq_close(file);
    mq_unlink(nom);
    return 0;
}
