int unsetenv(const char *n)
{
    int i = env_index(n);
    if (i >= 0) do environ[i] = environ[i + 1]; while (environ[i++]);
    return 0;
}
