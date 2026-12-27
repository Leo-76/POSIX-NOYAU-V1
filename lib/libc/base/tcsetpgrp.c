int tcsetpgrp(int f, pid_t g) { int v = g; return S3(ioctl, f, TIOCSPGRP, &v); }
