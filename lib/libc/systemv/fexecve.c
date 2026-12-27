int fexecve(int fd, char *const argv[], char *const envp[])
{
    return (int)cinq(SYS_execveat, fd, (long)"", (long)argv, (long)envp, AT_EMPTY_PATH);
}
