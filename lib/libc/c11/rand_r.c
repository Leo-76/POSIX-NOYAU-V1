int rand_r(unsigned *g) { *g = *g * 1103515245u + 12345u; return (int)((*g >> 16) & RAND_MAX); }
