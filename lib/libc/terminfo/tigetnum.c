int tigetnum(const char *n) { struct capacite *c = cherche(n); return !c || c->type == '@' ? -1 : c->type == 'n' ? (int)strtol(c->valeur, NULL, 0) : -2; }
