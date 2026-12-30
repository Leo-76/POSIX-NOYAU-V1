# contrib/ avec les outils de V1

Relevé produit par `python3 tools/contrib.py --rapport docs/contrib.md` (via `make contrib`, avec
`CONTRIB="--rapport docs/contrib.md"`). Compilation et édition de liens avec la bibliothèque de V1 ;
**rien n'est exécuté** : un programme lié peut encore mal se comporter sous V1.

| Dossier | Fichiers de bibliothèque liables | Programmes liés |
|---|---|---|
| `bsd-kernel` | 15 / 15 | 15 / 15 |
| `bsd43` | 13 / 13 | 13 / 13 |
| `pile-tcpip` | 6 / 6 | 1 / 2 |
| `v-17` | 16 / 35 | 101 / 128 |
| `v-24` | 751 / 1056 | 1 / 16 |
| `v-bsd` | 9 / 11 | 113 / 185 |
| total | 810 / 1136 | 244 / 359 |

## Exclus, par raison

### depend d'un fichier de contrib/v-24 lui-meme exclu (155)

`v-24/src/fcntl/creat.c` (px_open) `v-24/src/glob/glob.c` (px_readdir) `v-24/src/mqueue/mq_receive.c` (px_mq_timedreceive) `v-24/src/mqueue/mq_send.c` (px_mq_timedsend) `v-24/src/netif/if_nameindex.c` (px_if_nametoindex) `v-24/src/poll/poll.c` (px_ppoll) `v-24/src/process/fork.c` (px__Fork) `v-24/src/pthread/pthread_barrier_destroy.c` (px_pthread_mutex_unlock) `v-24/src/pthread/pthread_barrier_wait.c` (px_pthread_cond_broadcast, px_pthread_mutex_unlock) `v-24/src/pthread/pthread_cond_broadcast.c` (px_futex_wake) `v-24/src/pthread/pthread_cond_clockwait.c` (px_futex_wait) `v-24/src/pthread/pthread_cond_signal.c` (px_futex_wake) `v-24/src/pthread/pthread_cond_timedwait.c` (px_pthread_cond_clockwait) `v-24/src/pthread/pthread_cond_wait.c` (px_pthread_cond_clockwait) `v-24/src/pthread/pthread_mutex_clocklock.c` (px_futex_wait, px_thread_id) `v-24/src/pthread/pthread_mutex_lock.c` (px_pthread_mutex_clocklock) `v-24/src/pthread/pthread_mutex_setprioceiling.c` (px_pthread_mutex_unlock) `v-24/src/pthread/pthread_mutex_timedlock.c` (px_pthread_mutex_clocklock) `v-24/src/pthread/pthread_mutex_trylock.c` (px_thread_id) `v-24/src/pthread/pthread_mutex_unlock.c` (px_futex_wake, px_thread_id) `v-24/src/pthread/pthread_once.c` (px_futex_wait, px_futex_wake) `v-24/src/pthread/pthread_rwlock_clockrdlock.c` (px_thread_id) `v-24/src/pthread/pthread_rwlock_clockwrlock.c` (px_thread_id) `v-24/src/pthread/pthread_rwlock_rdlock.c` (px_pthread_rwlock_clockrdlock) `v-24/src/pthread/pthread_rwlock_timedrdlock.c` (px_pthread_rwlock_clockrdlock) `v-24/src/pthread/pthread_rwlock_timedwrlock.c` (px_pthread_rwlock_clockwrlock) `v-24/src/pthread/pthread_rwlock_tryrdlock.c` (px_pthread_mutex_unlock) `v-24/src/pthread/pthread_rwlock_trywrlock.c` (px_thread_id) `v-24/src/pthread/pthread_rwlock_unlock.c` (px_thread_id) `v-24/src/pthread/pthread_rwlock_wrlock.c` (px_pthread_rwlock_clockwrlock) `v-24/src/semaphore/sem_clockwait.c` (px_futex_wait) `v-24/src/semaphore/sem_post.c` (px_futex_wake) `v-24/src/semaphore/sem_timedwait.c` (px_sem_clockwait) `v-24/src/semaphore/sem_wait.c` (px_sem_clockwait) `v-24/src/signal/signal.c` (px_sigaction) `v-24/src/signal/sigwait.c` (px_sigwaitinfo) `v-24/src/signal/sigwaitinfo.c` (px_sigtimedwait) `v-24/src/socket/accept.c` (px_accept4) `v-24/src/socket/recv.c` (px_recvfrom) `v-24/src/socket/send.c` (px_sendto) `v-24/src/spawn/posix_spawn.c` (px_spawn_run) `v-24/src/spawn/posix_spawn_file_actions_addchdir.c` (px_spawn_add) `v-24/src/spawn/posix_spawn_file_actions_addclose.c` (px_spawn_add) `v-24/src/spawn/posix_spawn_file_actions_adddup2.c` (px_spawn_add) `v-24/src/spawn/posix_spawn_file_actions_addfchdir.c` (px_spawn_add) `v-24/src/spawn/posix_spawn_file_actions_addopen.c` (px_spawn_add) `v-24/src/spawn/posix_spawnp.c` (px_spawn_run) `v-24/src/stat/chmod.c` (px_fchmodat) `v-24/src/stat/fstat.c` (px_fstatat) `v-24/src/stat/lstat.c` (px_fstatat) `v-24/src/stat/mkdir.c` (px_mkdirat) `v-24/src/stat/mkfifo.c` (px_mknodat) `v-24/src/stat/mkfifoat.c` (px_mknodat) `v-24/src/stat/mknod.c` (px_mknodat) `v-24/src/stat/stat.c` (px_fstatat) `v-24/src/stdio/fclose.c` (px_io_flush, px_io_unlink) `v-24/src/stdio/fdopen.c` (px_io_link, px_io_mode) `v-24/src/stdio/fflush.c` (px_io_flush, px_io_flush_all) `v-24/src/stdio/fgetc.c` (px_io_getc) `v-24/src/stdio/fgetpos.c` (px_ftello) `v-24/src/stdio/fgets.c` (px_io_getc) `v-24/src/stdio/fmemopen.c` (px_io_link, px_io_mode) `v-24/src/stdio/fopen.c` (px_io_link, px_io_mode) `v-24/src/stdio/fprintf.c` (px_vfprintf) `v-24/src/stdio/fputc.c` (px_putc_unlocked) `v-24/src/stdio/fputs.c` (px_io_write) `v-24/src/stdio/fread.c` (px_io_read) `v-24/src/stdio/freopen.c` (px_io_flush, px_io_mode) `v-24/src/stdio/fscanf.c` (px_vfscanf) `v-24/src/stdio/fseek.c` (px_fseeko) `v-24/src/stdio/fseeko.c` (px_io_seek) `v-24/src/stdio/fsetpos.c` (px_fseeko) `v-24/src/stdio/ftell.c` (px_ftello) `v-24/src/stdio/ftello.c` (px_io_tell) `v-24/src/stdio/fwrite.c` (px_io_write) `v-24/src/stdio/getc.c` (px_fgetc) `v-24/src/stdio/getc_unlocked.c` (px_io_getc) `v-24/src/stdio/getchar.c` (px_stdin) `v-24/src/stdio/getchar_unlocked.c` (px_io_getc, px_stdin) `v-24/src/stdio/getdelim.c` (px_io_getc) `v-24/src/stdio/getline.c` (px_getdelim) `v-24/src/stdio/open_memstream.c` (px_io_link, px_io_new) `v-24/src/stdio/pclose.c` (px_fclose) `v-24/src/stdio/perror.c` (px_stderr) `v-24/src/stdio/popen.c` (px_fclose, px_fdopen) `v-24/src/stdio/printf.c` (px_stdout) `v-24/src/stdio/putc.c` (px_fputc) `v-24/src/stdio/putc_unlocked.c` (px_io_write) `v-24/src/stdio/putchar.c` (px_stdout) `v-24/src/stdio/putchar_unlocked.c` (px_stdout) `v-24/src/stdio/puts.c` (px_stdout) `v-24/src/stdio/rename.c` (px_renameat) `v-24/src/stdio/rewind.c` (px_io_seek) `v-24/src/stdio/scan.c` (px_io_getc, px_io_unget) `v-24/src/stdio/scanf.c` (px_stdin) `v-24/src/stdio/setbuf.c` (px_setvbuf) `v-24/src/stdio/setvbuf.c` (px_io_flush) `v-24/src/stdio/sscanf.c` (px_vsscanf) `v-24/src/stdio/tmpfile.c` (px_fdopen) `v-24/src/stdio/ungetc.c` (px_io_unget) `v-24/src/stdio/vfprintf.c` (px_io_flush, px_io_write) `v-24/src/stdio/vfscanf.c` (px_scan) `v-24/src/stdio/vprintf.c` (px_stdout) `v-24/src/stdio/vscanf.c` (px_stdin) `v-24/src/stdio/vsscanf.c` (px_scan) `v-24/src/stdio/wide.c` (px_io_getc, px_io_link) `v-24/src/stdlib/exit.c` (px_fflush) `v-24/src/syslog/closelog.c` (px_logstate) `v-24/src/syslog/connect.c` (px_logstate) `v-24/src/syslog/setlogmask.c` (px_logstate) `v-24/src/termios/cfsetispeed.c` (px_cfsetospeed) `v-24/src/threads/call_once.c` (px_pthread_once) `v-24/src/threads/cnd_broadcast.c` (px_pthread_cond_broadcast) `v-24/src/threads/cnd_signal.c` (px_pthread_cond_signal) `v-24/src/threads/cnd_timedwait.c` (px_pthread_cond_timedwait) `v-24/src/threads/cnd_wait.c` (px_pthread_cond_wait) `v-24/src/threads/mtx_lock.c` (px_pthread_mutex_lock) `v-24/src/threads/mtx_timedlock.c` (px_pthread_mutex_timedlock) `v-24/src/threads/mtx_trylock.c` (px_pthread_mutex_trylock) `v-24/src/threads/mtx_unlock.c` (px_pthread_mutex_unlock) `v-24/src/time/clock.c` (px_clock_gettime) `v-24/src/time/getdate.c` (px_localtime_r, px_mktime) `v-24/src/time/gmtime.c` (px_gmtime_r) `v-24/src/time/strftime_l.c` (px_strftime) `v-24/src/time/time.c` (px_clock_gettime) `v-24/src/time/timegm.c` (px_gmtime_r) `v-24/src/time/timespec_get.c` (px_clock_gettime) `v-24/src/unistd/access.c` (px_faccessat) `v-24/src/unistd/chown.c` (px_fchownat) `v-24/src/unistd/dup2.c` (px_dup3, px_fcntl) `v-24/src/unistd/lchown.c` (px_fchownat) `v-24/src/unistd/link.c` (px_linkat) `v-24/src/unistd/lockf.c` (px_fcntl) `v-24/src/unistd/pipe.c` (px_pipe2) `v-24/src/unistd/posix_close.c` (px_close) `v-24/src/unistd/readlink.c` (px_readlinkat) `v-24/src/unistd/rmdir.c` (px_unlinkat) `v-24/src/unistd/symlink.c` (px_symlinkat) `v-24/src/unistd/ttyname.c` (px_ttyname_r) `v-24/src/unistd/ttyname_r.c` (px_readlink) `v-24/src/unistd/unlink.c` (px_unlinkat) `v-24/src/utmpx/pututxline.c` (px_utmpx_matches) `v-24/src/wait/wait.c` (px_waitpid) `v-24/src/wchar/wcsftime.c` (px_strftime) `v-24/src/wctype/towctrans.c` (px_wctrans) `v-24/src/wctype/towctrans_l.c` (px_towctrans) `v-24/src/wctype/wctrans_l.c` (px_wctrans) `v-24/src/wordexp/wordexp.c` (px_posix_spawn, px_posix_spawn_file_actions_addclose) `v-24/tests/test.c` (px_strerror, px_strerror_r) `v-24/tests/test_netdb.c` (px_endhostent, px_endnetent) `v-24/tests/test_stdio.c` (px_fclose, px_fflush) `v-24/tests/test_stdlib.c` (px_exit, px_secure_getenv) `v-24/tests/test_sync.c` (px_mtx_lock, px_mtx_trylock) `v-24/tests/test_time.c` (px_clock, px_clock_getres) `v-24/tests/test_wide.c` (px_towctrans, px_wctrans)

### depend d'un fichier de contrib/v-bsd lui-meme exclu (46)

`v-bsd/ch01/shell1.c` (signal_restart) `v-bsd/ch08/system1.c` (pr_exit) `v-bsd/ch08/tellwait2.c` (TELL_CHILD, TELL_WAIT) `v-bsd/ch08/times1.c` (pr_exit) `v-bsd/ch08/wait1.c` (pr_exit) `v-bsd/ch09/orphan.c` (signal_restart) `v-bsd/ch10/critical.c` (signal_restart) `v-bsd/ch10/mask.c` (pr_mask, signal_restart) `v-bsd/ch10/read1.c` (signal_intr) `v-bsd/ch10/read2.c` (signal_restart) `v-bsd/ch10/reenter.c` (signal_restart) `v-bsd/ch10/sigtstp.c` (signal_restart) `v-bsd/ch10/sigusr.c` (signal_restart) `v-bsd/ch10/sleep2.c` (signal_restart) `v-bsd/ch10/suspend1.c` (pr_mask, signal_restart) `v-bsd/ch10/suspend2.c` (signal_restart) `v-bsd/ch10/systest.c` (signal_restart) `v-bsd/ch11/condvar.c` (sleep_us) `v-bsd/ch12/atfork.c` (sleep_us) `v-bsd/ch14/deadlock.c` (TELL_CHILD, TELL_PARENT) `v-bsd/ch14/mandatory.c` (TELL_CHILD, TELL_WAIT) `v-bsd/ch15/coprocess.c` (signal_restart) `v-bsd/ch15/devzero.c` (TELL_CHILD, TELL_PARENT) `v-bsd/ch15/fifoserver.c` (signal_restart) `v-bsd/ch15/pager1.c` (signal_restart) `v-bsd/ch15/pager2.c` (signal_restart) `v-bsd/ch16/ruptime.c` (tcp_connect) `v-bsd/ch18/raw.c` (signal_restart) `v-bsd/ch18/winch.c` (signal_restart) `v-bsd/exercises/ch10/ex10_11.c` (signal_intr) `v-bsd/exercises/ch10/ex10_12.c` (signal_restart) `v-bsd/exercises/ch10/ex10_5.c` (signal_restart) `v-bsd/exercises/ch10/ex10_6.c` (TELL_CHILD, TELL_PARENT) `v-bsd/exercises/ch13/ex13_4.c` (daemonize) `v-bsd/exercises/ch14/ex14_1.c` (sleep_us) `v-bsd/exercises/ch14/ex14_5.c` (sleep_us) `v-bsd/exercises/ch15/ex15_3.c` (pr_exit) `v-bsd/exercises/ch17/ex17_2.c` (TELL_CHILD, TELL_PARENT) `v-bsd/exercises/ch17/ex17_7.c` (fd_pipe) `v-bsd/exercises/ch19/ex19_9.c` (pr_exit, signal_restart) `v-bsd/print/print.c` (tcp_connect) `v-bsd/print/printq.c` (cli_conn) `v-bsd/pty/pty.c` (fd_pipe, signal_intr) `v-bsd/server/open1.c` (fd_pipe, recv_fd) `v-bsd/server/open2.c` (cli_conn, recv_fd) `v-bsd/server/opend1.c` (buf_args, send_err)

### 'struct stat' has no member named 'st_atim' (6)

`v-17/utils/cp.c` `v-17/utils/ln.c` `v-17/utils/mv.c` `v-17/utils/rm.c` `v-17/utils/touch.c` `v-bsd/ch04/zap.c`

### 'struct stat' has no member named 'st_mtim' (6)

`v-17/utils/[.c` `v-17/utils/diff.c` `v-17/utils/find.c` `v-17/utils/make.c` `v-17/utils/test.c` `v-24/tests/test_sys.c`

### en-tete absent : sys/vfs.h (6)

`v-24/src/process/fpathconf.c` `v-24/src/process/pathconf.c` `v-24/src/process/pathconf_value.c` `v-24/src/system/fstatvfs.c` `v-24/src/system/statfs_convert.c` `v-24/src/system/statvfs.c`

### fonction absente de la libc de V1 : __S8 (4)

`v-24/src/signal/pthread_sigmask.c` `v-24/src/signal/sigaction.c` `v-24/src/signal/sigprocmask.c` `v-24/src/signal/sigtimedwait.c`

### 'CBAUD' undeclared (first use in this function) (3)

`v-24/src/termios/cfgetispeed.c` `v-24/src/termios/cfgetospeed.c` `v-24/src/termios/cfsetospeed.c`

### 'LOG_DAEMON' undeclared (first use in this function) (3)

`v-24/tests/test_db.c` `v-bsd/ch13/reread.c` `v-bsd/ch16/ruptimed.c`

### 'struct dirent' has no member named 'd_reclen' (3)

`v-24/src/dirent/readdir.c` `v-24/src/dirent/readdir_r.c` `v-24/src/dirent/scandir.c`

### 'struct tm' has no member named 'tm_gmtoff' (3)

`v-17/src/time.c` `v-24/src/time/gmtime_r.c` `v-24/src/time/local.c`

### appel systeme a plus de trois arguments (la syscall() de V1 en prend trois) (3)

`v-17/src/syscalls.c` `v-24/src/stat/futimens.c` `v-24/src/system/utimes.c`

### en-tete absent : linux/futex.h (3)

`v-17/src/posix_misc.c` `v-17/src/sync.c` `v-24/src/pthread/futex.c`

### fonction absente de la libc de V1 : vfork (3)

`v-bsd/ch08/vfork1.c` `v-bsd/exercises/ch08/ex8_1.c` `v-bsd/exercises/ch08/ex8_2.c`

### unknown type name 'tcflag_t' (3)

`v-17/utils/stty.c` `v-24/src/termios/tcgetattr.c` `v-24/src/termios/tcsetattr.c`

### 'EDQUOT' undeclared (first use in this function) (2)

`v-17/src/string.c` `v-24/src/string/strerror.c`

### 'F_DUPFD_CLOEXEC' undeclared (first use in this function) (2)

`v-17/utils/sh/exec.c` `v-17/utils/sh/main.c`

### 'F_OFD_SETLK' undeclared (first use in this function) (2)

`v-bsd/exercises/ch14/ex14_6.c` `v-bsd/exercises/ch15/ex15_15.c`

### 'INADDR_LOOPBACK' undeclared (first use in this function) (2)

`v-bsd/exercises/ch16/ex16_3.c` `v-bsd/exercises/ch16/ex16_4.c`

### 'const struct tm' has no member named 'tm_gmtoff' (2)

`v-24/src/time/strftime.c` `v-24/tests/test_zone.c`

### 'tcflag_t' undeclared (first use in this function) (2)

`v-17/utils/more.c` `v-24/tests/test_ipc.c`

### appel systeme absent de V1 : SYS_mq_getsetattr (2)

`v-24/src/mqueue/mq_getattr.c` `v-24/src/mqueue/mq_setattr.c`

### appel systeme non admis : SYS_clock_getres (2)

`v-24/src/time/clock_getres.c` `v-24/src/time/timers.c`

### appel systeme non admis : SYS_close (2)

`v-24/src/mqueue/mq_close.c` `v-24/src/unistd/close.c`

### appel systeme non admis : SYS_gettid (2)

`v-17/src/timers.c` `v-24/src/signal/raise.c`

### appel systeme non admis : SYS_openat (2)

`v-17/src/system.c` `v-24/src/fcntl/openat.c`

### appel systeme non admis : SYS_ppoll (2)

`v-24/src/poll/ppoll.c` `v-24/src/unistd/pause.c`

### appel systeme non admis : SYS_sched_setscheduler (2)

`v-24/src/sched/sched_setscheduler.c` `v-24/src/spawn/run.c`

### appel systeme non admis : SYS_sched_yield (2)

`v-17/src/stdio.c` `v-24/src/sched/sched_yield.c`

### appel systeme non admis : SYS_setresgid (2)

`v-24/src/process/setegid.c` `v-24/src/process/setresgid.c`

### appel systeme non admis : SYS_setresuid (2)

`v-24/src/process/seteuid.c` `v-24/src/process/setresuid.c`

### en-tete absent : crypt.h (2)

`v-17/src/crypt.c` `v-17/tests/test_misc.c`

### en-tete absent : sys/auxv.h (2)

`v-24/src/process/sysconf.c` `v-24/src/stdlib/secure_getenv.c`

### en-tete absent : sys/random.h (2)

`v-17/src/netdb.c` `v-24/src/netdb/dns.c`

### en-tete absent : sys/sysmacros.h (2)

`v-17/utils/ls.c` `v-bsd/ch04/devrdev.c`

### fonction absente de la libc de V1 : __Sflag (2)

`v-24/src/stat/fstatat.c` `v-24/src/unistd/faccessat.c`

### fonction absente de la libc de V1 : __Soff (2)

`v-24/src/unistd/pread.c` `v-24/src/unistd/pwrite.c`

### fonction absente de la libc de V1 : __Spriority (2)

`v-24/src/mqueue/mq_timedreceive.c` `v-24/src/mqueue/mq_timedsend.c`

### fonction absente de la libc de V1 : sigabbrev_np (2)

`v-bsd/exercises/ch10/ex10_2.c` `v-bsd/exercises/ch10/ex10_9.c`

### variable 'req' has initializer but incomplete type (2)

`v-24/src/netif/if_indextoname.c` `v-24/src/netif/if_nametoindex.c`

### 'FIONREAD' undeclared (first use in this function) (1)

`v-24/tests/test_libs.c`

### 'F_SETOWN' undeclared (first use in this function) (1)

`v-bsd/exercises/ch16/ex16_6.c`

### 'GLOB_NOMAGIC' undeclared (first use in this function) (1)

`v-17/src/pattern.c`

### 'LOG_FACMASK' undeclared (first use in this function) (1)

`v-24/src/syslog/openlog.c`

### 'LOG_PERROR' undeclared (first use in this function) (1)

`v-17/src/database.c`

### 'LOG_PRIMASK' undeclared (first use in this function) (1)

`v-24/src/syslog/syslog.c`

### 'O_TMPFILE' undeclared (first use in this function) (1)

`v-24/src/fcntl/open.c`

### 'PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP' undeclared here (not in a function) (1)

`v-24/src/stdio/core.c`

### 'RLIMIT_MEMLOCK' undeclared (first use in this function) (1)

`v-bsd/ch07/getrlimit.c`

### 'RUN_LVL' undeclared (first use in this function) (1)

`v-24/src/utmpx/getutxid.c`

### 'SIOCATMARK' undeclared (first use in this function) (1)

`v-24/src/socket/sockatmark.c`

### 'TIOCGSID' undeclared (first use in this function) (1)

`v-24/src/termios/tcgetsid.c`

### '_CS_POSIX_V6_ILP32_OFF32_CFLAGS' undeclared (first use in this function) (1)

`v-24/src/process/confstr.c`

### '_SC_2_CHAR_TERM' undeclared here (not in a function) (1)

`v-17/utils/getconf.c`

### '_SC_HOST_NAME_MAX' undeclared (first use in this function) (1)

`v-24/tests/test_system.c`

### '_SC_PHYS_PAGES' undeclared (first use in this function) (1)

`v-17/tests/test_sysinfo.c`

### 'cc_t' undeclared (first use in this function) (1)

`v-bsd/ch18/settty.c`

### 'fenv_t' has no member named '__mxcsr' (1)

`v-17/src/fenv.c`

### 'mbstate_t' has no member named '__count' (1)

`v-17/src/wchar.c`

### 'nlink_t' undeclared (first use in this function) (1)

`v-bsd/exercises/ch02/ex2_2.c`

### 'regex_t' has no member named '__buffer' (1)

`v-17/src/regex.c`

### 'struct aiocb' has no member named '__return_value' (1)

`v-17/src/aio.c`

### 'struct stat' has no member named 'st_blksize' (1)

`v-bsd/exercises/ch16/ex16_2.c`

### 'struct stat' has no member named 'st_blocks' (1)

`v-17/utils/du.c`

### 'struct utsname' has no member named 'domainname' (1)

`v-bsd/exercises/ch06/ex6_3.c`

### appel systeme absent de V1 : SYS_exit_group (1)

`v-24/src/unistd/_exit.c`

### appel systeme absent de V1 : SYS_fdatasync (1)

`v-24/src/unistd/fdatasync.c`

### appel systeme absent de V1 : SYS_fsync (1)

`v-24/src/unistd/fsync.c`

### appel systeme absent de V1 : SYS_getdents64 (1)

`v-24/src/dirent/posix_getdents.c`

### appel systeme absent de V1 : SYS_getrusage (1)

`v-24/src/system/getrusage.c`

### appel systeme absent de V1 : SYS_mlockall (1)

`v-24/src/mman/mlockall.c`

### appel systeme absent de V1 : SYS_mq_notify (1)

`v-24/src/mqueue/mq_notify.c`

### appel systeme absent de V1 : SYS_mq_unlink (1)

`v-24/src/mqueue/mq_unlink.c`

### appel systeme absent de V1 : SYS_munlock (1)

`v-24/src/mman/munlock.c`

### appel systeme absent de V1 : SYS_munlockall (1)

`v-24/src/mman/munlockall.c`

### appel systeme absent de V1 : SYS_readv (1)

`v-24/src/system/readv.c`

### appel systeme absent de V1 : SYS_rt_sigpending (1)

`v-24/src/signal/sigpending.c`

### appel systeme absent de V1 : SYS_rt_sigqueueinfo (1)

`v-24/src/signal/sigqueue.c`

### appel systeme absent de V1 : SYS_rt_sigsuspend (1)

`v-24/src/signal/sigsuspend.c`

### appel systeme absent de V1 : SYS_writev (1)

`v-24/src/system/writev.c`

### appel systeme non admis : SYS_accept4 (1)

`v-24/src/socket/accept4.c`

### appel systeme non admis : SYS_bind (1)

`v-24/src/socket/bind.c`

### appel systeme non admis : SYS_clock_gettime (1)

`v-24/src/time/clock_gettime.c`

### appel systeme non admis : SYS_clock_settime (1)

`v-24/src/time/clock_settime.c`

### appel systeme non admis : SYS_connect (1)

`v-24/src/socket/connect.c`

### appel systeme non admis : SYS_dup3 (1)

`v-24/src/unistd/dup3.c`

### appel systeme non admis : SYS_execveat (1)

`v-24/src/unistd/fexecve.c`

### appel systeme non admis : SYS_fchdir (1)

`v-24/src/unistd/fchdir.c`

### appel systeme non admis : SYS_fchmodat (1)

`v-24/src/stat/fchmodat.c`

### appel systeme non admis : SYS_fchown (1)

`v-24/src/unistd/fchown.c`

### appel systeme non admis : SYS_fchownat (1)

`v-24/src/unistd/fchownat.c`

### appel systeme non admis : SYS_fcntl (1)

`v-24/src/fcntl/fcntl.c`

### appel systeme non admis : SYS_fork (1)

`v-24/src/process/_Fork.c`

### appel systeme non admis : SYS_getpeername (1)

`v-24/src/socket/getpeername.c`

### appel systeme non admis : SYS_getpriority (1)

`v-24/src/system/getpriority.c`

### appel systeme non admis : SYS_getrandom (1)

`v-24/src/unistd/getentropy.c`

### appel systeme non admis : SYS_getresgid (1)

`v-24/src/unistd/getresgid.c`

### appel systeme non admis : SYS_getresuid (1)

`v-24/src/unistd/getresuid.c`

### appel systeme non admis : SYS_getsockname (1)

`v-24/src/socket/getsockname.c`

### appel systeme non admis : SYS_getsockopt (1)

`v-24/src/socket/getsockopt.c`

### appel systeme non admis : SYS_linkat (1)

`v-24/src/unistd/linkat.c`

### appel systeme non admis : SYS_listen (1)

`v-24/src/socket/listen.c`

### appel systeme non admis : SYS_madvise (1)

`v-24/src/mman/posix_madvise.c`

### appel systeme non admis : SYS_mkdirat (1)

`v-24/src/stat/mkdirat.c`

### appel systeme non admis : SYS_mknodat (1)

`v-24/src/stat/mknodat.c`

### appel systeme non admis : SYS_mlock (1)

`v-24/src/mman/mlock.c`

### appel systeme non admis : SYS_mmap (1)

`v-24/src/mman/mmap.c`

### appel systeme non admis : SYS_mprotect (1)

`v-24/src/mman/mprotect.c`

### appel systeme non admis : SYS_msgctl (1)

`v-24/src/ipc/msgctl.c`

### appel systeme non admis : SYS_msgget (1)

`v-24/src/ipc/msgget.c`

### appel systeme non admis : SYS_msgrcv (1)

`v-24/src/ipc/msgrcv.c`

### appel systeme non admis : SYS_msgsnd (1)

`v-24/src/ipc/msgsnd.c`

### appel systeme non admis : SYS_msync (1)

`v-24/src/mman/msync.c`

### appel systeme non admis : SYS_munmap (1)

`v-24/src/mman/munmap.c`

### appel systeme non admis : SYS_nanosleep (1)

`v-24/src/time/nanosleep.c`

### appel systeme non admis : SYS_pipe2 (1)

`v-24/src/unistd/pipe2.c`

### appel systeme non admis : SYS_readlinkat (1)

`v-24/src/unistd/readlinkat.c`

### appel systeme non admis : SYS_recvfrom (1)

`v-24/src/socket/recvfrom.c`

### appel systeme non admis : SYS_recvmsg (1)

`v-24/src/socket/recvmsg.c`

### appel systeme non admis : SYS_sched_get_priority_max (1)

`v-24/src/sched/sched_get_priority_max.c`

### appel systeme non admis : SYS_sched_get_priority_min (1)

`v-24/src/sched/sched_get_priority_min.c`

### appel systeme non admis : SYS_sched_getparam (1)

`v-24/src/sched/sched_getparam.c`

### appel systeme non admis : SYS_sched_getscheduler (1)

`v-24/src/sched/sched_getscheduler.c`

### appel systeme non admis : SYS_sched_rr_get_interval (1)

`v-24/src/sched/sched_rr_get_interval.c`

### appel systeme non admis : SYS_sched_setparam (1)

`v-24/src/sched/sched_setparam.c`

### appel systeme non admis : SYS_select (1)

`v-24/src/system/select.c`

### appel systeme non admis : SYS_semctl (1)

`v-24/src/ipc/semctl.c`

### appel systeme non admis : SYS_semget (1)

`v-24/src/ipc/semget.c`

### appel systeme non admis : SYS_semop (1)

`v-24/src/ipc/semop.c`

### appel systeme non admis : SYS_sendmsg (1)

`v-24/src/socket/sendmsg.c`

### appel systeme non admis : SYS_sendto (1)

`v-24/src/socket/sendto.c`

### appel systeme non admis : SYS_setpriority (1)

`v-24/src/system/setpriority.c`

### appel systeme non admis : SYS_setregid (1)

`v-24/src/process/setregid.c`

### appel systeme non admis : SYS_setreuid (1)

`v-24/src/process/setreuid.c`

### appel systeme non admis : SYS_setsockopt (1)

`v-24/src/socket/setsockopt.c`

### appel systeme non admis : SYS_shmat (1)

`v-24/src/ipc/shmat.c`

### appel systeme non admis : SYS_shmctl (1)

`v-24/src/ipc/shmctl.c`

### appel systeme non admis : SYS_shmdt (1)

`v-24/src/ipc/shmdt.c`

### appel systeme non admis : SYS_shmget (1)

`v-24/src/ipc/shmget.c`

### appel systeme non admis : SYS_shutdown (1)

`v-24/src/socket/shutdown.c`

### appel systeme non admis : SYS_sigaltstack (1)

`v-24/src/signal/sigaltstack.c`

### appel systeme non admis : SYS_socket (1)

`v-24/src/socket/socket.c`

### appel systeme non admis : SYS_socketpair (1)

`v-24/src/socket/socketpair.c`

### appel systeme non admis : SYS_symlinkat (1)

`v-24/src/unistd/symlinkat.c`

### appel systeme non admis : SYS_truncate (1)

`v-24/src/unistd/truncate.c`

### appel systeme non admis : SYS_unlinkat (1)

`v-24/src/unistd/unlinkat.c`

### appel systeme non admis : SYS_utimensat (1)

`v-24/src/stat/utimensat.c`

### appel systeme non admis : SYS_wait4 (1)

`v-24/src/wait/waitpid.c`

### appel systeme non admis : SYS_waitid (1)

`v-24/src/wait/waitid.c`

### en-tete absent : linux/if.h (1)

`pile-tcpip/app/pile.c`

### en-tete absent : shadow.h (1)

`v-bsd/exercises/ch06/ex6_2.c`

### en-tete absent : sys/acct.h (1)

`v-bsd/ch08/acctprint.c`

### en-tete absent : sys/fsuid.h (1)

`v-bsd/server/opend2.c`

### en-tete absent : sys/statfs.h (1)

`v-17/src/sysinfo.c`

### expected ' (1)

`v-bsd/ch05/buf.c`

### fonction absente de la libc de V1 : WCOREDUMP (1)

`v-bsd/lib/proc.c`

### fonction absente de la libc de V1 : __Sadvice (1)

`v-24/src/fcntl/posix_fadvise.c`

### fonction absente de la libc de V1 : __Sattr (1)

`v-24/src/mqueue/mq_open.c`

### fonction absente de la libc de V1 : __Se (1)

`v-24/src/system/pselect.c`

### fonction absente de la libc de V1 : __Slen (1)

`v-24/src/fcntl/posix_fallocate.c`

### fonction absente de la libc de V1 : __Slimit (1)

`v-24/src/system/getrlimit.c`

### fonction absente de la libc de V1 : __Srem (1)

`v-24/src/time/clock_nanosleep.c`

### fonction absente de la libc de V1 : __Sto (1)

`v-24/src/stdio/renameat.c`

### fonction absente de la libc de V1 : explicit_bzero (1)

`v-bsd/ch18/getpass.c`

### fonction absente de la libc de V1 : inet_aton (1)

`v-24/src/netdb/getaddrinfo.c`

### fonction absente de la libc de V1 : inet_network (1)

`v-24/src/netdb/entries.c`

### fonction absente de la libc de V1 : mempcpy (1)

`v-bsd/print/printd.c`

### instruction syscall de Linux dans le code (1)

`v-17/src/setjmp.S`

### invalid application of 'sizeof' to incomplete type 'struct __locale_struct' (1)

`v-17/src/locale.c`

### pasting "__S" and "(" does not give a valid preprocessing token (1)

`v-24/src/system/setrlimit.c`

### programme non lie : 'F_DUPFD_CLOEXEC' undeclared (first use in this function) (1)

`v-17/utils/sh`

### redefinition of 'struct group' (1)

`v-24/src/aio/aio.c`

### redefinition of 'struct stat' (1)

`v-24/tests/test_math.c`

### returning 'const int32_t \*' from a function with return type 'wctrans_t' makes integer from pointer without a cast (1)

`v-24/src/wctype/wctrans.c`

### storage size of 'cred' isn't known (1)

`v-bsd/lib/ipc.c`

### symboles sans definition : __xpg_basename (1)

`v-24/tests/test_misc.c`

### symboles sans definition : p17___isoc99_fscanf, p17___isoc99_swscanf, p17_fclose (1)

`v-17/tests/test_stdio.c`

### symboles sans definition : p17___isoc99_sscanf, p17_bsearch, p17_fnmatch (1)

`v-17/tests/test_text.c`

### symboles sans definition : p17___sigsetjmp, p17__setjmp, p17_alphasort (1)

`v-17/tests/test_system.c`

### symboles sans definition : p17_acos, p17_acosh, p17_asin (1)

`v-17/tests/test_math.c`

### symboles sans definition : p17_catclose, p17_catgets, p17_catopen (1)

`v-17/tests/test_locale.c`

### symboles sans definition : p17_endhostent, p17_freeaddrinfo, p17_getaddrinfo (1)

`v-17/tests/test_netdb.c`

### symboles sans definition : p17_fork, p17_pthread_atfork, p17_pthread_barrier_destroy (1)

`v-17/tests/test_sync.c`

### symboles sans definition : p17_posix_trace_attr_getname, p17_posix_trace_attr_init, p17_posix_trace_attr_setinherited (1)

`v-17/tests/test_trace.c`

### symboles sans definition : utmpxname (1)

`v-17/utils/who.c`

### unknown type name 'off64_t' (1)

`v-bsd/exercises/ch05/ex5_7.c`
