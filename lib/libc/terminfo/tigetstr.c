char *tigetstr(const char *n) { struct capacite *c = cherche(n); return !c || c->type == '@' ? NULL : c->type == 's' ? c->valeur : (char *)-1; }
