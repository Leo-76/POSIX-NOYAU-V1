int tcgetwinsize(int f, struct winsize *w) { return S3(ioctl, f, TIOCGWINSZ, w); }
