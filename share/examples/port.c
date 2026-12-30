/* port : un message a la maniere de Mach, du fils vers le pere. Propre a ce systeme (voir
   <mach/message.h>) : ni POSIX, ni compatible avec les programmes de Mach ou de Darwin. */
#include <mach/message.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

struct lettre { mach_msg_header_t h; char texte[64]; };

int main(void)
{
    const char *nom = "exemple-port";
    mach_port_t port;
    struct lettre m;
    if (mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE, &port) != KERN_SUCCESS
        || bootstrap_register(mach_task_self(), nom, port) != KERN_SUCCESS) {
        fprintf(stderr, "port: creation impossible\n");
        return 1;
    }
    pid_t fils = fork();
    if (fils < 0) { perror("fork"); return 1; }
    if (!fils) {
        mach_port_t vers;
        if (bootstrap_look_up(mach_task_self(), nom, &vers) != KERN_SUCCESS) _exit(1);
        memset(&m, 0, sizeof m);
        strcpy(m.texte, "salut du fils");
        m.h.msgh_remote_port = vers;
        _exit(mach_msg(&m.h, MACH_SEND_MSG | MACH_SEND_TIMEOUT, sizeof m, 0, MACH_PORT_NULL, 2000, MACH_PORT_NULL) != MACH_MSG_SUCCESS);
    }
    struct pollfd p = { mach_port_fd(port), POLLIN, 0 };    /* le port s'attend comme un fichier */
    if (p.fd < 0 || poll(&p, 1, 5000) != 1) { fprintf(stderr, "port: rien recu\n"); return 1; }
    memset(&m, 0, sizeof m);
    if (mach_msg(&m.h, MACH_RCV_MSG | MACH_RCV_TIMEOUT, 0, sizeof m, port, 2000, MACH_PORT_NULL) != MACH_MSG_SUCCESS) {
        fprintf(stderr, "port: reception impossible\n");
        return 1;
    }
    m.texte[sizeof m.texte - 1] = 0;
    printf("message : %s\n", m.texte);
    waitpid(fils, NULL, 0);
    mach_port_destroy(mach_task_self(), port);
    return 0;
}
