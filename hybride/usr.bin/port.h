/* le message qu'echangent portwait et portsend */
#include <libc.h>
#include <mach/message.h>
struct mot { mach_msg_header_t h; char texte[256]; };
