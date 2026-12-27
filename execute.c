/* execute.c - running commands and pipes */
#include "msh.h"

/* code which runs inside the child process. It never returns */
static void run_child(char **argv)
{
    /* builtin inside a pipe, like: pwd | wc */
    if (is_builtin(argv[0]))
        exit(run_builtin(argv));

    execvp(argv[0], argv);

    /* we reach here only if execvp failed */
    if (errno == ENOENT)
    {
        fprintf(stderr, "%s: command not found\n", argv[0]);
        exit(127);
    }
    perror(argv[0]);
    exit(126);
}

/* create one child for every command and connect them with pipes */
static void run_job(char ***cmds, int n, int background, char *text)
{
    struct job *j = create_job(text, n);
    int fd[2];
    int prev_read = -1;   /* read end of the previous pipe */
    int i;
    pid_t pid;

    for (i = 0; i < n; i++)
    {
        /* every command except the last one needs a new pipe */
        if (i < n - 1 && pipe(fd) < 0)
        {
            perror("pipe");
            break;
        }

        fflush(stdout);
        pid = fork();
        if (pid < 0)
        {
            perror("fork");
            if (i < n - 1)
            {
                close(fd[0]);
                close(fd[1]);
            }
            break;
        }

        if (pid == 0)
        {
            /* CHILD */
            /* put all processes of this job in one group. pgid is 0 for
             * the first child, which means "use my own pid" */
            setpgid(0, j->pgid);

            /* foreground job gets the terminal, so ctrl+c and ctrl+z
             * go to it and not to msh */
            if (!background)
                tcsetpgrp(STDIN_FILENO, getpgrp());

            reset_signals();

            if (prev_read != -1)      /* input from previous pipe */
            {
                dup2(prev_read, STDIN_FILENO);
                close(prev_read);
            }
            if (i < n - 1)            /* output to next pipe */
            {
                close(fd[0]);
                dup2(fd[1], STDOUT_FILENO);
                close(fd[1]);
            }

            run_child(cmds[i]);
        }

        /* PARENT */
        if (j->pgid == 0)
            j->pgid = pid;
        setpgid(pid, j->pgid);   /* done in both, to avoid a race */
        j->procs[i].pid = pid;

        /* parent must close the pipe ends, else reader never gets EOF */
        if (prev_read != -1)
            close(prev_read);
        prev_read = -1;
        if (i < n - 1)
        {
            close(fd[1]);
            prev_read = fd[0];
        }
    }

    if (prev_read != -1)
        close(prev_read);

    j->count = i;   /* how many were really created */
    if (j->count == 0)
    {
        free_job(j);
        last_status = 1;
        return;
    }

    add_job(j);

    if (background)
    {
        printf("[%d] %d\n", j->number, (int)j->pgid);
        last_status = 0;
    }
    else
    {
        wait_foreground(j);
    }
}

/* takes the full line typed by the user and runs it */
void execute_line(char *line)
{
    char *text, *rest, *part;
    char ***cmds;
    int background = 0;
    int n = 1;
    int len, i;
    int error = 0;

    /* remove spaces at the end */
    len = strlen(line);
    while (len > 0 && (line[len - 1] == ' ' || line[len - 1] == '\t'))
        line[--len] = '\0';

    /* skip spaces at the start */
    while (*line == ' ' || *line == '\t')
        line++;

    if (*line == '\0')   /* user just pressed enter */
        return;

    text = strdup(line);   /* keep a copy for the jobs command */

    /* check for & at the end */
    len = strlen(line);
    if (line[len - 1] == '&')
    {
        background = 1;
        line[len - 1] = '\0';
    }

    /* number of commands = number of pipes + 1 */
    for (i = 0; line[i] != '\0'; i++)
        if (line[i] == '|')
            n++;

    cmds = calloc(n, sizeof(char **));
    if (cmds == NULL || text == NULL)
    {
        perror("malloc");
        exit(1);
    }

    rest = line;
    for (i = 0; i < n; i++)
    {
        part = strsep(&rest, "|");
        cmds[i] = split_words(part);
        if (cmds[i][0] == NULL)   /* like "ls |" */
            error = 1;
    }

    if (error)
    {
        fprintf(stderr, "msh: syntax error\n");
        last_status = 2;
    }
    else if (n == 1 && !background && cmds[0][1] == NULL &&
             strncmp(cmds[0][0], "PS1=", 4) == 0)
    {
        /* only one word starting with PS1= , so "PS1 = x" won't match */
        setenv("PS1", cmds[0][0] + 4, 1);
        last_status = 0;
    }
    else if (n == 1 && !background && is_builtin(cmds[0][0]))
    {
        /* must run in msh itself, a child cannot change our directory */
        last_status = run_builtin(cmds[0]);
    }
    else
    {
        run_job(cmds, n, background, text);
    }

    for (i = 0; i < n; i++)
        free(cmds[i]);
    free(cmds);
    free(text);
}
