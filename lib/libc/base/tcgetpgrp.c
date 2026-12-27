pid_t tcgetpgrp(int f) { int g; return S3(ioctl, f, TIOCGPGRP, &g) < 0 ? -1 : g; }
