/* builtins.c - commands which msh runs by itself */
#include "msh.h"

int is_builtin(char *name)
{
    return strcmp(name, "exit") == 0 || strcmp(name, "cd") == 0 ||
           strcmp(name, "pwd") == 0 || strcmp(name, "jobs") == 0 ||
           strcmp(name, "fg") == 0 || strcmp(name, "bg") == 0;
}

/* returns the exit status of the builtin */
int run_builtin(char **argv)
{
    if (strcmp(argv[0], "exit") == 0)
    {
        exit(last_status);
    }
    else if (strcmp(argv[0], "cd") == 0)
    {
        char *dir = argv[1];

        if (dir == NULL)        /* only "cd" goes to home */
            dir = getenv("HOME");

        if (dir == NULL || chdir(dir) < 0)
        {
            perror("cd");
            return 1;
        }
    }
    else if (strcmp(argv[0], "pwd") == 0)
    {
        /* with NULL, getcwd does the malloc for us */
        char *cwd = getcwd(NULL, 0);

        if (cwd == NULL)
        {
            perror("pwd");
            return 1;
        }
        printf("%s\n", cwd);
        free(cwd);
    }
    else if (strcmp(argv[0], "jobs") == 0)
    {
        print_jobs();
    }
    else if (strcmp(argv[0], "fg") == 0)
    {
        return do_fg(argv);
    }
    else if (strcmp(argv[0], "bg") == 0)
    {
        return do_bg(argv);
    }

    return 0;
}
