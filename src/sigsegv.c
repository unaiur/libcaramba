
#ifdef SIGCATCH_ENABLED
#define UNW_LOCAL_ONLY

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <libunwind.h>

#include <caramba/log.h>

#define WRITE_LITERAL(FD, LIT) write(FD, LIT, sizeof(LIT) - 1)

static void write_hex(int fd, long value)
{
    char buf[20];
    char *ptr = buf + sizeof buf;
    if (value == 0) {
        *--ptr = '0';
    } else {
        while (value != 0) {
            int d = value % 16;
            *--ptr = d + (d < 10 ? '0' : 'A' - 10);
            value = value / 16;
        }
    }
    *--ptr = 'x';
    *--ptr = '0';
    write(fd, ptr, buf + sizeof buf - ptr);
}

static void sigsegv_handler(int signo, siginfo_t *si, void *context)
{
    (void)signo;
    
    WRITE_LITERAL(2, "Got SIGSEGV accessing ");
    write_hex(2, (long) si->si_addr);

    WRITE_LITERAL(2, " from:");
    unw_cursor_t cursor;
    unw_word_t ip;
    unw_context_t *ucontext = context;
	unw_word_t func_offset;
	char func_name[128];

    if (unw_init_local(&cursor, ucontext) < 0) {
        return;
    }
    do {
        WRITE_LITERAL(2, "\n    ");
        unw_get_reg(&cursor, UNW_REG_IP, &ip);
        write_hex(2, ip);
        if (unw_get_proc_name(&cursor, func_name, sizeof func_name, &func_offset) != 0) {
            WRITE_LITERAL(2, "[");
            write(2, func_name, strlen(func_name));
            WRITE_LITERAL(2, "+");
            write_hex(2, func_offset);
            WRITE_LITERAL(2, "]");
        }
    } while (unw_step(&cursor) > 0);
    WRITE_LITERAL(2, "\n");
}

void install_sigsegv_handler()
{
    struct sigaction sa;

    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
    sa.sa_sigaction = sigsegv_handler;
    if (sigaction(SIGSEGV, &sa, NULL) == -1) {
        LOG_WARN("Error configuring SIGSEGV handler: %s", strerror(errno));
    }
}

#else
void install_sigsegv_handler()
{
}
#endif