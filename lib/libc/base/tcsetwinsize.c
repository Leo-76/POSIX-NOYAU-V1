int tcsetwinsize(int f, const struct winsize *w) { return S3(ioctl, f, TIOCSWINSZ, w); }
