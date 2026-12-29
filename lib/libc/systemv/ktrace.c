/* ktrace et utrace (<sys/ktrace.h>) */
#include <sys/ktrace.h>
int ktrace(const char *fichier, int ops, int points, int pid)
{
    return (int)S3(ktrace, fichier, (unsigned long)(unsigned)points << 8 | (ops & 0xff), pid);
}
int utrace(const void *adresse, unsigned long n) { return (int)S2(utrace, adresse, n); }
