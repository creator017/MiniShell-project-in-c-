/* input.c - prompt, reading the line and splitting it */
#include "msh.h"

void print_prompt(void)
{
    printf("%s", getenv("PS1"));
    fflush(stdout);   /* there is no '\n' so we have to flush */
}

/*
 * Reads one line from the keyboard.
 * We use pselect() to wait, because it allows our signals only while
 * we are waiting. So a signal can never disturb the rest of the program.
 * Returns NULL on end of file.
 */
char *read_line(void)
{
    int size = 64;
    int len = 0;
    char *line = malloc(size);
    char ch;
    fd_set set;

    if (line == NULL)
    {
        perror("malloc");
        exit(1);
    }

    while (1)
    {
        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);

        if (pselect(STDIN_FILENO + 1, &set, NULL, NULL, NULL, &wait_mask) < 0)
        {
            if (errno != EINTR)
            {
                perror("pselect");
                exit(1);
            }

            /* a signal came. check which one */
            if (got_sigint || got_sigtstp)
            {
                /* ctrl+c or ctrl+z with no program running: new prompt */
                got_sigint = 0;
                got_sigtstp = 0;
                len = 0;
                printf("\n");
                print_prompt();
            }
            if (got_sigchld)
            {
                got_sigchld = 0;
                reap_children();
                if (report_done_jobs(1))
                    print_prompt();
            }
            continue;
        }

        /* read one character */
        if (read(STDIN_FILENO, &ch, 1) <= 0)
        {
            if (len == 0)
            {
                free(line);
                return NULL;
            }
            break;
        }

        if (ch == '\n')
            break;

        /* make the buffer bigger if it is full */
        if (len + 1 >= size)
        {
            size = size * 2;
            line = realloc(line, size);
            if (line == NULL)
            {
                perror("realloc");
                exit(1);
            }
        }
        line[len++] = ch;
    }

    line[len] = '\0';
    return line;
}

/*
 * Splits "ls -l /dev" into {"ls", "-l", "/dev", NULL}
 * It also replaces $? $$ and $SHELL with their values.
 */
char **split_words(char *str)
{
    static char status_text[20];
    static char pid_text[20];
    char **argv;
    char *word;
    int i = 0;

    /* number of words can never be more than this */
    argv = malloc((strlen(str) / 2 + 2) * sizeof(char *));
    if (argv == NULL)
    {
        perror("malloc");
        exit(1);
    }

    sprintf(status_text, "%d", last_status);
    sprintf(pid_text, "%d", (int)shell_pid);

    word = strtok(str, " \t");
    while (word != NULL)
    {
        if (strcmp(word, "$?") == 0)
            argv[i] = status_text;
        else if (strcmp(word, "$$") == 0)
            argv[i] = pid_text;
        else if (strcmp(word, "$SHELL") == 0)
            argv[i] = getenv("SHELL");
        else
            argv[i] = word;

        i++;
        word = strtok(NULL, " \t");
    }
    argv[i] = NULL;   /* execvp needs NULL at the end */

    return argv;
}
