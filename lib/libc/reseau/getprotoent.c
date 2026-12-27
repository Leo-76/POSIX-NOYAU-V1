struct protoent *getprotoent(void)
{
    static struct protoent e;
    if (!suivant(&protocoles)) return NULL;
    e.p_name = protocoles.mot[0]; e.p_proto = atoi(protocoles.mot[1]); e.p_aliases = protocoles.mot + 2;
    return &e;
}
