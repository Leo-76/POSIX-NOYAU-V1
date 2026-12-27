int slk_clear(void) { if (!E->slk_fen) return ERR; werase(E->slk_fen); return slk_refresh(); }
