int tcsetattr(int f, int q, const struct termios *t) { (void)q; return S3(ioctl, f, TCSETS, t); }
