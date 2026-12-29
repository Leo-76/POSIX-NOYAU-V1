int eventfd(unsigned int depart, int f) { return (int)A(eventfd, depart, f, 0, 0, 0); }
int eventfd_read(int fd, eventfd_t *v) { return read(fd, v, 8) == 8 ? 0 : -1; }
int eventfd_write(int fd, eventfd_t v) { return write(fd, &v, 8) == 8 ? 0 : -1; }
int timerfd_create(int horloge, int f) { return (int)A(timerfd_create, horloge, f, 0, 0, 0); }
int timerfd_settime(int fd, int f, const struct itimerspec *neuf, struct itimerspec *ancien) { return (int)A(timerfd_settime, fd, f, neuf, ancien, 0); }
int timerfd_gettime(int fd, struct itimerspec *s) { return (int)A(timerfd_gettime, fd, s, 0, 0, 0); }
int signalfd(int fd, const sigset_t *masque, int f) { return (int)A(signalfd, fd, masque, f, 0, 0); }
int inotify_init1(int f) { return (int)A(inotify_init, f, 0, 0, 0, 0); }
int inotify_init(void) { return inotify_init1(0); }
int inotify_add_watch(int fd, const char *chemin, unsigned int masque) { return (int)A(inotify_add_watch, fd, chemin, masque, 0, 0); }
int inotify_rm_watch(int fd, int wd) { return (int)A(inotify_rm_watch, fd, wd, 0, 0, 0); }
