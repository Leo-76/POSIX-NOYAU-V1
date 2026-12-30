/* /dev/reseau : partage entre le noyau et les programmes */
#ifndef RESEAU_DEV_H
#define RESEAU_DEV_H
#define RESEAU_MAC 0x5201       /* ioctl : copie les 6 octets de l'adresse de la carte */
#define RESEAU_LIT_IP 0x5202    /* ioctl : lit la configuration IP du noyau */
#define RESEAU_POSE_IP 0x5203   /* ioctl : la change (root) ; adresse 0 : pile eteinte */
#define TRAME_MAX 1514          /* en-tete Ethernet compris, sans CRC */

struct reseau_ip { unsigned int adresse, masque, passerelle; };   /* en ordre reseau */

/* routes ajoutees, en plus du reseau de la carte et de la passerelle */
#define RESEAU_AJOUTE_ROUTE 0x5205      /* ioctl (root) */
#define RESEAU_RETIRE_ROUTE 0x5206      /* ioctl (root) */
#define RESEAU_LIT_ROUTE 0x5207         /* ioctl : la route de rang donne (netstat -r) */
struct reseau_route { unsigned int dest, masque, via; int rang; };   /* adresses en ordre reseau */

/* ioctl sur une prise, ouverts a tous : RESEAU_LIT_IP, et la prise de rang i (netstat) */
#define RESEAU_PRISE 0x5204
enum { PRISE_LIBRE, PRISE_ECOUTE, PRISE_CONNECTEE, PRISE_LIEE, PRISE_OUVERTE };
struct reseau_prise {
    int rang, domaine, type, etat;                  /* rang : donne par l'appelant */
    unsigned int adr_loc, adr_dist;                 /* IPv4, en ordre reseau ; AF_INET6 : 0 pour ::, sinon ::1 */
    unsigned short port_loc, port_dist;
    char chemin[64];                                /* AF_UNIX */
};
#endif
