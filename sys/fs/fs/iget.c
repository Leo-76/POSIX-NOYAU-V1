struct inode *iget(struct inode *ip) { ip->refs++; return ip; }
