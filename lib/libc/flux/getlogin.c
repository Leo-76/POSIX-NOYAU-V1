/* le nom est tenu par le noyau (setlogin, a l'ouverture de session) ; LOGNAME ne compte pas */
char *getlogin(void)
{
    static char nom[LOGIN_NAME_MAX];
    return syscall(SYS_getlogin, (long)nom, sizeof nom, 0) ? NULL : nom;
}
int setlogin(const char *nom) { return (int)syscall(SYS_setlogin, (long)nom, 0, 0); }
