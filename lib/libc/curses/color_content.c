static short teintes[8][3] = { { 0, 0, 0 }, { 680, 0, 0 }, { 0, 680, 0 }, { 680, 680, 0 }, { 0, 0, 680 }, { 680, 0, 680 }, { 0, 680, 680 }, { 680, 680, 680 } };
int color_content(short c, short *r, short *v, short *b) { if (c < 0 || c > 7 || !E->couleurs) return ERR; *r = teintes[c][0]; *v = teintes[c][1]; *b = teintes[c][2]; return OK; }
