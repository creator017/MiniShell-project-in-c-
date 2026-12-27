/* main.c - the starting point of msh */
#include "msh.h"

int last_status = 0;
pid_t shell_pid;

int main(void)
{
    char path[4096];
    ssize_t len;
    char *line;

    shell_pid = getpid();

    /* /proc/self/exe is a link to our own program. We store it in SHELL */
    len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len > 0)
    {
        path[len] = '\0';   /* readlink does not add '\0' */
        setenv("SHELL", path, 1);
    }

    /* default prompt */
    setenv("PS1", "msh> ", 1);

    setup_signals();

    while (1)
    {
        /* tell the user about background jobs which have finished */
        reap_children();
        report_done_jobs(0);

        print_prompt();

        line = read_line();
        if (line == NULL)   /* ctrl+d */
        {
            printf("\n");
            break;
        }

        execute_line(line);
        free(line);
    }

    return last_status;
}
