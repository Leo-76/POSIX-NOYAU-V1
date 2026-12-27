int waitid(idtype_t genre, id_t id, siginfo_t *info, int options)
{
    __entre_point();
    int r = (int)cinq(SYS_waitid, genre, id, (long)info, options, 0);
    __sort_point();
    return r;
}
