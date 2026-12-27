/* jobs.c - job list, waiting, fg, bg and jobs */
#include "msh.h"

static struct job *job_list = NULL;

struct job *create_job(char *command, int count)
{
    struct job *j = calloc(1, sizeof(struct job));

    if (j != NULL)
    {
        j->procs = calloc(count, sizeof(struct process));
        j->command = strdup(command);
    }
    if (j == NULL || j->procs == NULL || j->command == NULL)
    {
        perror("malloc");
        exit(1);
    }
    j->count = count;
    return j;
}

void free_job(struct job *j)
{
    free(j->procs);
    free(j->command);
    free(j);
}

/* add at the end, so the last node is the latest job */
void add_job(struct job *j)
{
    struct job *temp = job_list;

    if (job_list == NULL)
    {
        j->number = 1;
        job_list = j;
        return;
    }
    while (temp->next != NULL)
        temp = temp->next;

    j->number = temp->number + 1;
    temp->next = j;
}

void remove_job(struct job *j)
{
    struct job **pp = &job_list;

    while (*pp != NULL && *pp != j)
        pp = &(*pp)->next;

    if (*pp == j)
    {
        *pp = j->next;
        free_job(j);
    }
}

/* 1 if all processes of the job have finished */
static int job_done(struct job *j)
{
    int i;

    for (i = 0; i < j->count; i++)
        if (!j->procs[i].done)
            return 0;
    return 1;
}

/* 1 if at least one process is still running */
static int job_running(struct job *j)
{
    int i;

    for (i = 0; i < j->count; i++)
        if (!j->procs[i].done && !j->procs[i].stopped)
            return 1;
    return 0;
}

/* save what waitpid told us about this pid */
static void update_process(pid_t pid, int status)
{
    struct job *j;
    int i;

    for (j = job_list; j != NULL; j = j->next)
    {
        for (i = 0; i < j->count; i++)
        {
            if (j->procs[i].pid != pid || j->procs[i].done)
                continue;

            if (WIFSTOPPED(status))
            {
                j->procs[i].stopped = 1;
            }
            else
            {
                j->procs[i].done = 1;
                j->procs[i].status = status;
            }
            return;
        }
    }
}

/* collect children without blocking, so no zombies are left */
void reap_children(void)
{
    int status;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0)
        update_process(pid, status);
}

/* print finished background jobs and remove them. returns how many */
int report_done_jobs(int at_prompt)
{
    struct job *j = job_list;
    struct job *next;
    int status;
    int printed = 0;

    while (j != NULL)
    {
        next = j->next;   /* save it, because j may be freed */

        if (job_done(j))
        {
            if (at_prompt && printed == 0)
                printf("\n");

            /* status of a pipe = status of its last command */
            status = j->procs[j->count - 1].status;

            if (WIFEXITED(status))
                printf("[%d] %d exited with status %d    %s\n", j->number,
                       (int)j->pgid, WEXITSTATUS(status), j->command);
            else
                printf("[%d] %d killed by signal %d    %s\n", j->number,
                       (int)j->pgid, WTERMSIG(status), j->command);

            remove_job(j);
            printed++;
        }
        j = next;
    }
    fflush(stdout);
    return printed;
}

/* wait till the foreground job finishes or gets stopped */
void wait_foreground(struct job *j)
{
    struct termios modes;
    int have_modes;
    int status;
    pid_t pid;

    /* remember terminal settings, a program like vim changes them */
    have_modes = (tcgetattr(STDIN_FILENO, &modes) == 0);

    tcsetpgrp(STDIN_FILENO, j->pgid);   /* give terminal to the job */

    while (job_running(j))
    {
        pid = waitpid(-1, &status, WUNTRACED);
        if (pid < 0)
        {
            if (errno == EINTR)
                continue;
            perror("waitpid");
            break;
        }
        update_process(pid, status);
    }

    tcsetpgrp(STDIN_FILENO, getpgrp());  /* take the terminal back */
    if (have_modes)
        tcsetattr(STDIN_FILENO, TCSADRAIN, &modes);

    if (job_done(j))
    {
        status = j->procs[j->count - 1].status;

        if (WIFEXITED(status))
        {
            last_status = WEXITSTATUS(status);
        }
        else
        {
            /* same rule as bash: 128 + signal number */
            last_status = 128 + WTERMSIG(status);
            printf("\n");
        }
        remove_job(j);
    }
    else
    {
        /* ctrl+z was pressed. keep the job in the list */
        last_status = 128 + SIGTSTP;
        printf("\n[%d] Stopped    pid %d    %s\n",
               j->number, (int)j->pgid, j->command);
    }
}

void print_jobs(void)
{
    struct job *j;

    reap_children();   /* get the latest state first */

    for (j = job_list; j != NULL; j = j->next)
    {
        if (job_done(j))   /* will be reported before next prompt */
            continue;

        printf("[%d] %d %s    %s\n", j->number, (int)j->pgid,
               job_running(j) ? "Running" : "Stopped", j->command);
    }
}

/*
 * Find the job for fg and bg.
 * If a pid is given, search for it. Else take the latest job.
 * only_stopped is used by bg.
 */
static struct job *find_job(char *pid_text, int only_stopped)
{
    struct job *j;
    struct job *found = NULL;
    int i;

    for (j = job_list; j != NULL; j = j->next)
    {
        if (job_done(j))
            continue;

        if (pid_text != NULL)
        {
            for (i = 0; i < j->count; i++)
                if (j->procs[i].pid == atoi(pid_text))
                    return j;
        }
        else if (!only_stopped || !job_running(j))
        {
            found = j;   /* keeps the last matching one */
        }
    }
    return found;
}

/* send SIGCONT to the whole process group */
static int continue_job(struct job *j)
{
    int i;

    for (i = 0; i < j->count; i++)
        j->procs[i].stopped = 0;

    /* negative pid means the whole group */
    if (kill(-j->pgid, SIGCONT) < 0)
    {
        perror("kill");
        return -1;
    }
    return 0;
}

int do_fg(char **argv)
{
    struct job *j;

    reap_children();
    j = find_job(argv[1], 0);
    if (j == NULL)
    {
        fprintf(stderr, "fg: no such job\n");
        return 1;
    }

    printf("%s\n", j->command);
    fflush(stdout);

    /* give the terminal before waking it up */
    tcsetpgrp(STDIN_FILENO, j->pgid);
    if (continue_job(j) < 0)
    {
        tcsetpgrp(STDIN_FILENO, getpgrp());
        return 1;
    }

    wait_foreground(j);
    return last_status;
}

int do_bg(char **argv)
{
    struct job *j;

    reap_children();
    j = find_job(argv[1], 1);
    if (j == NULL)
    {
        fprintf(stderr, "bg: no stopped job\n");
        return 1;
    }

    if (continue_job(j) < 0)
        return 1;

    printf("[%d] %d    %s\n", j->number, (int)j->pgid, j->command);
    return 0;
}
