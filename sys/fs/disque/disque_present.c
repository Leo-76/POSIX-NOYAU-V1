int disque_present(struct inode *ip, u64 p) { u32 *t = indirects[numero(ip)]; return t && t[p]; }
