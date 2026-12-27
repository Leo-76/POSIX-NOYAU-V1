void *memccpy(void *restrict d, const void *restrict s, int c, size_t n)
{
    unsigned char *a = d; const unsigned char *b = s;
    while (n--) if ((*a++ = *b++) == (unsigned char)c) return a;
    return NULL;
}
