static void reglage48(void) { a48[0] = 0xe66d; a48[1] = 0xdeec; a48[2] = 5; c48 = 0xb; }
void srand48(long g) { x48[0] = 0x330e; x48[1] = g; x48[2] = g >> 16; reglage48(); }
