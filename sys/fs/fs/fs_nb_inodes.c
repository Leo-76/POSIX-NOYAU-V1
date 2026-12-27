u32 fs_nb_inodes(void) { u32 n = 0; for (int i = 0; i < NINODE; i++) n += inodes[i].utilise; return n; }
