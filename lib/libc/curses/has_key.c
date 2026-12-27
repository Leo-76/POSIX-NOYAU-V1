int has_key(int code) { for (unsigned i = 0; i < sizeof touches / sizeof *touches; i++) if (touches[i].code == code) return cap(touches[i].nom) != NULL; return 0; }
