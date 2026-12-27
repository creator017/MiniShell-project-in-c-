/* msh.h - common things used by all the .c files */
#ifndef MSH_H
#define MSH_H

#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/select.h>

/* one child process */
struct process
{
    pid_t pid;
    int status;     /* status given by waitpid */
    int done;       /* 1 if it has finished */
    int stopped;    /* 1 if it is stopped (ctrl+z) */
};

/* one job = one command line. "ls | wc" is one job with 2 processes */
struct job
{
    int number;              /* the [1] [2] that we print */
    pid_t pgid;              /* process group id (pid of first child) */
    struct process *procs;   /* array of processes */
    int count;               /* how many processes */
    char *command;           /* what the user typed */
    struct job *next;        /* linked list, so no limit on jobs */
};

/* global variables (defined in main.c) */
extern int last_status;      /* for echo $? */
extern pid_t shell_pid;      /* for echo $$ */

/* flags set by the signal handlers */
extern volatile sig_atomic_t got_sigint;
extern volatile sig_atomic_t got_sigtstp;
extern volatile sig_atomic_t got_sigchld;
extern sigset_t wait_mask;   /* signal mask with nothing of ours blocked */

/* input.c */
void print_prompt(void);
char *read_line(void);
char **split_words(char *str);

/* execute.c */
void execute_line(char *line);

/* builtins.c */
int is_builtin(char *name);
int run_builtin(char **argv);

/* jobs.c */
struct job *create_job(char *command, int count);
void add_job(struct job *j);
void remove_job(struct job *j);
void free_job(struct job *j);
void wait_foreground(struct job *j);
void reap_children(void);
int report_done_jobs(int at_prompt);
void print_jobs(void);
int do_fg(char **argv);
int do_bg(char **argv);

/* signals.c */
void setup_signals(void);
void reset_signals(void);

#endif
