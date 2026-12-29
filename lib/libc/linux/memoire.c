int memfd_create(const char *nom, unsigned int f) { return (int)A(memfd_create, nom, f, 0, 0, 0); }
int mincore(void *a, size_t n, unsigned char *v) { return (int)A(mincore, a, n, v, 0, 0); }
int madvise(void *a, size_t n, int avis) { return (int)A(madvise, a, n, avis, 0, 0); }
void *mremap(void *a, size_t ancienne, size_t neuve, int f) { return (void *)A(mremap, a, ancienne, neuve, f, 0); }
