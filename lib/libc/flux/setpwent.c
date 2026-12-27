/* ---------- comptes : /etc/passwd et /etc/group ---------- */
static int champs(char *l, char **c, int n)
{
    int k = 0;
    l[strcspn(l, "\n")] = 0;
    while (k < n) { c[k++] = l; if (!(l = strchr(l, ':'))) break; *l++ = 0; }
    return k;
}
static FILE *fpw, *fgr;
void setpwent(void) { if (fpw) rewind(fpw); }
