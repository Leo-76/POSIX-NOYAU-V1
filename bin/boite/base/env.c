static int fait_env(int ac, char **av)
{
    for (int i = 0; environ[i]; i++) puts(environ[i]);
    return erreur;
}
