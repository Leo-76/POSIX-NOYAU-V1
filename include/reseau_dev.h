/* /dev/reseau : partage entre le noyau et les programmes */
#ifndef RESEAU_DEV_H
#define RESEAU_DEV_H
#define RESEAU_MAC 0x5201       /* ioctl : copie les 6 octets de l'adresse de la carte */
#define RESEAU_LIT_IP 0x5202    /* ioctl : lit la configuration IP du noyau */
#define RESEAU_POSE_IP 0x5203   /* ioctl : la change (root) ; adresse 0 : pile eteinte */
#define TRAME_MAX 1514          /* en-tete Ethernet compris, sans CRC */

struct reseau_ip { unsigned int adresse, masque, passerelle; };   /* en ordre reseau */
#endif
