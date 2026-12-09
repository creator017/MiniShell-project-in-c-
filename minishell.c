#include "minishell.h"

// Global job list
Job *job_list = NULL;
int next_job_id = 1;

int main() {
    init_shell();
    main_loop();
    return 0;
}

void init_shell() {
    // Initialize the shell (e.g., set up environment, signal handlers)
    init_signal_handlers();
}

void main_loop() {
    char input[MAX_INPUT_SIZE];
    char *args[MAX_ARGS];

    while (1) {
        printf("minishell> ");
        if (fgets(input, sizeof(input), stdin) == NULL) {
            if (feof(stdin)) {
                exit(0); // End of file (Ctrl+D)
            }
            continue;
        }

        parse_command(input, args);
        if (args[0] != NULL) {
            execute_command(args);
        }
    }
}

void parse_command(char *input, char **args) {
    // Tokenize the input string into arguments and  store in args

}

int execute_command(char **args) {
    if (is_builtin_command(args)) {
        handle_builtin_command(args);
    } else {
        handle_redirection_and_piping(args);
    }
    return 0;
}

int is_builtin_command(char **args) {
    // Check if the command is a built-in command (e.g., cd, exit, fg, bg)
    if (strcmp(args[0], "cd") == 0 || strcmp(args[0], "exit") == 0 ||
        strcmp(args[0], "fg") == 0 || strcmp(args[0], "bg") == 0 ||
        strcmp(args[0], "jobs") == 0) {
        return 1;
    }
    return 0;
}

void handle_builtin_command(char **args) {
    // Handle built-in commands
    // cd, exit, fg, bg, jobs etc
}

void handle_redirection_and_piping(char **args) {
    // Handle redirection and piping
    // This is a placeholder for actual implementation
}

void signal_handler(int sig) {
    // Handle signals
}

void init_signal_handlers() {
    // Initialize signal handlers

}

void add_job(pid_t pid, char *command) {
    // Add a job to the job list
}

void remove_job(pid_t pid) {
    // Remove a job from the job list
}

void list_jobs() {
    // List all jobs
}

void bring_job_to_foreground(int job_id) {
    // Bring a job to the foreground
}

void send_job_to_background(int job_id) {
    // Send a job to the background
}
