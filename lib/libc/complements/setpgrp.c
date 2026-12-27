pid_t setpgrp(void) { setpgid(0, 0); return getpgrp(); }
