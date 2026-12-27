/* ---------- fmtmsg ---------- */
static int ecrit_message(int fd, const char *etiquette, int gravite, const char *texte, const char *action, const char *repere)
{
    static const char *const g[] = { "", "HALT", "ERROR", "WARNING", "INFO" };
    char l[512];
    int n = snprintf(l, sizeof l, "%s%s%s%s%s%s%s%s%s%s%s\n",
        etiquette ? etiquette : "", etiquette ? ": " : "", g[gravite], gravite ? ": " : "", texte ? texte : "",
        action || repere ? "\n" : "", action ? "TO FIX: " : "", action ? action : "", action && repere ? "  " : "", repere ? repere : "", "");
    if (n > (int)sizeof l - 1) n = sizeof l - 1, l[n - 1] = '\n';
    return write(fd, l, n) == n;
}
int fmtmsg(long classe, const char *etiquette, int gravite, const char *texte, const char *action, const char *repere)
{
    if (gravite < MM_NOSEV || gravite > MM_INFO) return MM_NOTOK;
    int demandes = 0, rates = 0, r = 0;
    if (classe & MM_PRINT) { demandes++; if (!ecrit_message(2, etiquette, gravite, texte, action, repere)) rates++, r |= MM_NOMSG; }
    if (classe & MM_CONSOLE) {
        demandes++;
        int f = open("/dev/console", O_WRONLY);
        if (f < 0 || !ecrit_message(f, etiquette, gravite, texte, action, repere)) rates++, r |= MM_NOCON;
        if (f >= 0) close(f);
    }
    return rates && rates == demandes ? MM_NOTOK : r;
}
