static unsigned long graine = 1;
int rand(void) { graine = graine * 1103515245 + 12345; return (graine >> 16) & RAND_MAX; }
