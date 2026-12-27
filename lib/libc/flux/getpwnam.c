static struct passwd *cherche_pw(const char *nom, uid_t u)
{
    struct passwd *p;
    endpwent();
    while ((p = getpwent())) if (nom ? !strcmp(p->pw_name, nom) : p->pw_uid == u) break;
    endpwent();
    return p;
}
struct passwd *getpwnam(const char *n) { return cherche_pw(n, 0); }
