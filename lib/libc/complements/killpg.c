int killpg(pid_t g, int s) { if (g < 0) { errno = EINVAL; return -1; } return kill(g ? -g : 0, s); }
