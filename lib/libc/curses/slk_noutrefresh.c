int slk_noutrefresh(void) { if (!E->slk_fen) return ERR; int y = E->voulu->cy, x = E->voulu->cx; wnoutrefresh(E->slk_fen); E->voulu->cy = y; E->voulu->cx = x; return OK; }
