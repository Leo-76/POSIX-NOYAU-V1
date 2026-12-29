/* horloges a la maniere de Mach ; non compatible binaire avec Mach ni XNU.
   La resolution est celle du tic du noyau (10 ms). */
#ifndef MACH_CLOCK_H
#define MACH_CLOCK_H
#include "message.h"

#define KERN_ABORTED 14
#define KERN_TERMINATED 37
#define KERN_OPERATION_TIMED_OUT 49

#define SYSTEM_CLOCK 0                  /* depuis le demarrage, jamais reglee */
#define CALENDAR_CLOCK 1                /* depuis le 1er janvier 1970 */
#define TIME_ABSOLUTE 0
#define TIME_RELATIVE 1
#define NSEC_PER_SEC 1000000000UL

typedef struct { unsigned int tv_sec; int tv_nsec; } mach_timespec_t;
typedef int clock_serv_t, clock_id_t_mach, sleep_type_t;
struct mach_timebase_info { unsigned int numer, denom; };
typedef struct mach_timebase_info mach_timebase_info_data_t, *mach_timebase_info_t;

/* operations de l'appel : les temps sont en nanosecondes */
#define MACH_CLOCK_LIT 1
#define MACH_CLOCK_ATTEND 2

kern_return_t host_get_clock_service(host_t host, int clock_id, clock_serv_t *clock);
kern_return_t clock_get_time(clock_serv_t clock, mach_timespec_t *time);
kern_return_t clock_sleep(clock_serv_t clock, sleep_type_t type, mach_timespec_t time, mach_timespec_t *wakeup);
unsigned long mach_absolute_time(void);                 /* nanosecondes depuis le demarrage */
kern_return_t mach_timebase_info(mach_timebase_info_t info);
kern_return_t mach_wait_until(unsigned long deadline);
#endif
