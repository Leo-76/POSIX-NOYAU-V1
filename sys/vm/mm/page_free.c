void page_free(void *v) { struct libre *p = v; if (--refs[(u64)v / PAGE]) return; p->suiv = libres; libres = p; n_libres++; vm_compteurs.rendues++; }
