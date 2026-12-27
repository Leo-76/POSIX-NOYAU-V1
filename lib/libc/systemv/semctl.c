int semctl(int i, int num, int cmd, ...)
{
    long arg = 0;
    if (cmd == SETVAL || cmd == GETALL || cmd == SETALL || cmd == IPC_STAT || cmd == IPC_SET || cmd == IPC_STAT_INDEX) {
        va_list a; va_start(a, cmd);
        arg = cmd == SETVAL ? (long)va_arg(a, int) : va_arg(a, long);       /* les membres de l'union de l'appelant */
        va_end(a);
    }
    return (int)cinq(SYS_semctl, i, num, cmd, arg, 0);
}
