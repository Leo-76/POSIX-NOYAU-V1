pid_t tcgetsid(int fd) { pid_t g = tcgetpgrp(fd); return g < 0 ? -1 : getsid(g); }
