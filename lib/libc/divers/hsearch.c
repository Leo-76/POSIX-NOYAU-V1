ENTRY *hsearch(ENTRY e, ACTION a)
{
    if (!table) return NULL;
    size_t h = 5381;
    for (const char *c = e.key; *c; c++) h = h * 33 + (unsigned char)*c;
    for (size_t i = 0; i < places; i++) {
        ENTRY *x = &table[(h + i) % places];
        if (!x->key) {
            if (a != ENTER) return NULL;
            *x = e; occupees++;
            return x;
        }
        if (!strcmp(x->key, e.key)) return x;
    }
    errno = ENOMEM;
    return NULL;
}
