int mlockall(int f) { if (!f || (f & ~(MCL_CURRENT | MCL_FUTURE))) { errno = EINVAL; return -1; } return 0; }
