clock_t clock(void) { struct tms t; times(&t); return t.tms_utime + t.tms_stime; }
