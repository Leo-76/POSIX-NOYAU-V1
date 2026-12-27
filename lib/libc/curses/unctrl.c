char *unctrl(chtype c)
{
    static char b[8];
    int x = c & A_CHARTEXT, n = 0;
    if (x >= 128) b[n++] = 'M', b[n++] = '-', x -= 128;
    if (x < 32 || x == 127) b[n++] = '^', b[n++] = x == 127 ? '?' : x + 64;
    else b[n++] = x;
    b[n] = 0;
    return b;
}
