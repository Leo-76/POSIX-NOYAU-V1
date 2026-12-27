int tcgetattr(int f, struct termios *t) { return S3(ioctl, f, TCGETS, t); }
