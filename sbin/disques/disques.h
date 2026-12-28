/* mkfs mount umount mknod icheck dcheck ncheck clri dump restor */
#include <libc.h>
#include <ospfs.h>

#define COMMANDE(n) int cmd_##n(int ac, char **av)
COMMANDE(mkfs); COMMANDE(mount); COMMANDE(umount); COMMANDE(mknod); COMMANDE(icheck); COMMANDE(dcheck);
COMMANDE(ncheck); COMMANDE(clri); COMMANDE(dump); COMMANDE(restor);
