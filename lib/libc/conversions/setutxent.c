/* ---------- utmpx ---------- */
#define UTMPX "/var/run/utmpx"
static int ut_fd = -1;
static struct utmpx ut;
static int ut_ouvre(void)
{
    if (ut_fd < 0) {
        ut_fd = open(UTMPX, O_RDWR | O_CLOEXEC);
        if (ut_fd < 0) ut_fd = open(UTMPX, O_RDONLY | O_CLOEXEC);
    }
    return ut_fd;
}
void setutxent(void) { if (ut_fd >= 0) lseek(ut_fd, 0, SEEK_SET); }
