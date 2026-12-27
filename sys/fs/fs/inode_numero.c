static struct inode inodes[NINODE];
struct inode *racine;
static struct inode *point_montage, *racine_disque;
struct inode *inode_numero(u32 n) { return &inodes[n - 1]; }
