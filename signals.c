/* signals.c - signal handling */
#include "msh.h"

volatile sig_atomic_t got_sigint = 0;
volatile sig_atomic_t got_sigtstp = 0;
volatile sig_atomic_t got_sigchld = 0;
sigset_t wait_mask;

/* handler only sets a flag. printf etc. are not safe inside a handler */
static void handler(int signum)
{
    if (signum == SIGINT)
        got_sigint = 1;
    else if (signum == SIGTSTP)
        got_sigtstp = 1;
    else if (signum == SIGCHLD)
        got_sigchld = 1;
}

void setup_signals(void)
{
    struct sigaction sa;
    sigset_t block;

    memset(&sa, 0, sizeof(sa));
    sigemptyset(&sa.sa_mask);
    sa.sa_handler = handler;

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTSTP, &sa, NULL);
    sigaction(SIGCHLD, &sa, NULL);

    /* without this msh gets stopped when it takes the terminal back */
    signal(SIGTTOU, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);

    /* keep our signals blocked. pselect() unblocks them while waiting */
    sigemptyset(&block);
    sigaddset(&block, SIGINT);
    sigaddset(&block, SIGTSTP);
    sigaddset(&block, SIGCHLD);
    sigprocmask(SIG_BLOCK, &block, &wait_mask);

    sigdelset(&wait_mask, SIGINT);
    sigdelset(&wait_mask, SIGTSTP);
    sigdelset(&wait_mask, SIGCHLD);
}

/* child must behave like a normal program, so set everything to default */
void reset_signals(void)
{
    signal(SIGINT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);
    signal(SIGCHLD, SIG_DFL);
    signal(SIGTTOU, SIG_DFL);
    signal(SIGTTIN, SIG_DFL);
    sigprocmask(SIG_SETMASK, &wait_mask, NULL);
}
