#ifndef ARPA_INET_H
#define ARPA_INET_H
#include "../libc.h"
unsigned htonl(unsigned), ntohl(unsigned);
unsigned short htons(unsigned short), ntohs(unsigned short);
in_addr_t inet_addr(const char *);
char *inet_ntoa(struct in_addr);
int inet_pton(int, const char *, void *);
const char *inet_ntop(int, const void *, char *, socklen_t);
#endif
