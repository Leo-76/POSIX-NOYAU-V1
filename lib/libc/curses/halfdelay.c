int halfdelay(int d) { if (d < 1 || d > 255) return ERR; cbreak(); E->demi = d * 100; return OK; }
