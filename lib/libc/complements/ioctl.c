/* commande a un pilote ; le troisieme argument est celui que la commande attend */
int ioctl(int fd, int commande, ...)
{
    __builtin_va_list a;
    __builtin_va_start(a, commande);
    void *p = __builtin_va_arg(a, void *);
    __builtin_va_end(a);
    return S3(ioctl, fd, commande, p);
}
