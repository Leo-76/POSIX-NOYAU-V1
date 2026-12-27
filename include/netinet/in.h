#ifndef NETINET_IN_H
#define NETINET_IN_H
#include "../sys/socket.h"
#include "../arpa/inet.h"
#define INADDR_ANY ((in_addr_t)0)
#define INADDR_BROADCAST ((in_addr_t)0xffffffff)
#define INADDR_NONE ((in_addr_t)0xffffffff)
#define INADDR_LOOPBACK ((in_addr_t)0x7f000001)
#define IN_CLASSA(a) ((((in_addr_t)(a)) & 0x80000000) == 0)
#define INET_ADDRSTRLEN 16
#define INET6_ADDRSTRLEN 46
#define IN6ADDR_ANY_INIT { { 0 } }
#define IN6ADDR_LOOPBACK_INIT { { 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1 } }
extern const struct in6_addr in6addr_any, in6addr_loopback;
#define __Z(a, n) ((a)->s6_addr[n] == 0)
#define __Z10(a) (__Z(a,0)&&__Z(a,1)&&__Z(a,2)&&__Z(a,3)&&__Z(a,4)&&__Z(a,5)&&__Z(a,6)&&__Z(a,7)&&__Z(a,8)&&__Z(a,9))
#define __Z12(a) (__Z10(a)&&__Z(a,10)&&__Z(a,11))
#define IN6_IS_ADDR_UNSPECIFIED(a) (__Z12(a)&&__Z(a,12)&&__Z(a,13)&&__Z(a,14)&&__Z(a,15))
#define IN6_IS_ADDR_LOOPBACK(a) (__Z12(a)&&__Z(a,12)&&__Z(a,13)&&__Z(a,14)&&(a)->s6_addr[15]==1)
#define IN6_IS_ADDR_MULTICAST(a) ((a)->s6_addr[0]==0xff)
#define IN6_IS_ADDR_LINKLOCAL(a) ((a)->s6_addr[0]==0xfe&&((a)->s6_addr[1]&0xc0)==0x80)
#define IN6_IS_ADDR_SITELOCAL(a) ((a)->s6_addr[0]==0xfe&&((a)->s6_addr[1]&0xc0)==0xc0)
#define IN6_IS_ADDR_V4MAPPED(a) (__Z10(a)&&(a)->s6_addr[10]==0xff&&(a)->s6_addr[11]==0xff)
#define IN6_IS_ADDR_V4COMPAT(a) (__Z12(a)&&!IN6_IS_ADDR_UNSPECIFIED(a)&&!IN6_IS_ADDR_LOOPBACK(a))
#define __MC(a, p) (IN6_IS_ADDR_MULTICAST(a)&&((a)->s6_addr[1]&15)==(p))
#define IN6_IS_ADDR_MC_NODELOCAL(a) __MC(a,1)
#define IN6_IS_ADDR_MC_LINKLOCAL(a) __MC(a,2)
#define IN6_IS_ADDR_MC_SITELOCAL(a) __MC(a,5)
#define IN6_IS_ADDR_MC_ORGLOCAL(a) __MC(a,8)
#define IN6_IS_ADDR_MC_GLOBAL(a) __MC(a,14)
#endif
