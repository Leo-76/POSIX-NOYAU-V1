/* ports et messages a la maniere de Mach (sous-ensemble) ; non compatible
   binaire avec Mach ni XNU. Un port appartient au processus qui l'a cree :
   lui seul recoit ; les processus du meme utilisateur, et root, envoient. */
#ifndef MACH_MESSAGE_H
#define MACH_MESSAGE_H
#include "mach_host.h"      /* meme dossier : sert aussi au noyau */

typedef unsigned int mach_port_t, mach_port_name_t, mach_msg_return_t, mach_msg_option_t, mach_msg_timeout_t;
#define MACH_PORT_NULL 0u
#define MACH_PORT_RIGHT_RECEIVE 1
#define MACH_PORT_QLIMIT 8              /* messages en attente par port */
#define MACH_MSG_SIZE_MAX 4096          /* en-tete compris */

#define KERN_NO_SPACE 3
#define KERN_NAME_EXISTS 13
#define KERN_INVALID_NAME 15
#define KERN_INVALID_RIGHT 17

typedef struct {
    unsigned int msgh_bits;             /* rendu tel quel */
    unsigned int msgh_size;             /* en-tete compris */
    mach_port_t msgh_remote_port;       /* a l'envoi : destination ; a la reception : port de reponse */
    mach_port_t msgh_local_port;        /* a l'envoi : port de reponse ; a la reception : port servi */
    unsigned int msgh_voucher_port;     /* a la reception : processus de l'expediteur */
    int msgh_id;
} mach_msg_header_t;

#define MACH_SEND_MSG           0x00000001u
#define MACH_RCV_MSG            0x00000002u
#define MACH_SEND_TIMEOUT       0x00000010u
#define MACH_RCV_TIMEOUT        0x00000100u
#define MACH_MSG_TIMEOUT_NONE   0u

#define MACH_MSG_SUCCESS                0x00000000u
#define MACH_SEND_INVALID_DEST          0x10000003u
#define MACH_SEND_TIMED_OUT             0x10000004u
#define MACH_SEND_INTERRUPTED           0x10000007u
#define MACH_SEND_MSG_TOO_SMALL         0x10000008u
#define MACH_SEND_INVALID_DATA          0x10000002u
#define MACH_SEND_NO_BUFFER             0x1000000du
#define MACH_SEND_TOO_LARGE             0x1000000eu
#define MACH_RCV_INVALID_NAME           0x10004002u
#define MACH_RCV_TIMED_OUT              0x10004003u
#define MACH_RCV_TOO_LARGE              0x10004004u     /* le message reste en file */
#define MACH_RCV_INTERRUPTED            0x10004005u
#define MACH_RCV_INVALID_DATA           0x10004008u
#define MACH_RCV_PORT_DIED              0x10004009u

/* les arguments de mach_msg, passes au noyau par leur adresse */
struct mach_msg_appel {
    mach_msg_header_t *msg;
    mach_msg_option_t option;
    unsigned int send_size, rcv_size;
    mach_port_t rcv_name;
    mach_msg_timeout_t timeout;         /* millisecondes */
};

/* operations de l'appel mach_port */
#define MACH_OP_ALLOUE 1
#define MACH_OP_DETRUIT 2
#define MACH_OP_INSCRIT 3
#define MACH_OP_CHERCHE 4
#define BOOTSTRAP_NAME_MAX 32           /* zero final compris */

mach_port_t mach_task_self(void);
mach_port_t mach_reply_port(void);
kern_return_t mach_port_allocate(mach_port_t task, int right, mach_port_name_t *name);
kern_return_t mach_port_destroy(mach_port_t task, mach_port_name_t name);
kern_return_t mach_port_deallocate(mach_port_t task, mach_port_name_t name);
mach_msg_return_t mach_msg(mach_msg_header_t *msg, mach_msg_option_t option, unsigned int send_size,
                           unsigned int rcv_size, mach_port_name_t rcv_name, mach_msg_timeout_t timeout,
                           mach_port_name_t notify);
/* propre a ce systeme : un descripteur lisible quand un message attend sur le port (poll, select, kevent,
   epoll) ; -1 et errno si le port n'est pas a ce processus */
int mach_port_fd(mach_port_t port);
/* annuaire des ports par nom */
kern_return_t bootstrap_register(mach_port_t task, const char *name, mach_port_t port);
kern_return_t bootstrap_look_up(mach_port_t task, const char *name, mach_port_t *port);
#endif
