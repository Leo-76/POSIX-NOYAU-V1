int disque_lit(struct inode *ip, u64 p, void *d) { return lit(indirects[numero(ip)][p], d); }
