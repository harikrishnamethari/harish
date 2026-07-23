#include "../include/shell.h"
#include <fcntl.h>
#include <signal.h>
#include <errno.h>

#define MAX_JOBS 100

// Define the Job structure
typedef struct {
    int id;
    pid_t pid;
    char cmd[256];
    int active;
} Job;

Job jobs_list[MAX_JOBS];
int job_counter = 1;

// Helper to track a new background job
void add_job(pid_t pid, char **args) {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (!jobs_list[i].active) {
            jobs_list[i].id = job_counter++;
            jobs_list[i].pid = pid;
            jobs_list[i].cmd[0] = '\0';

            // Reconstruct the command string for displaying
            for (int j = 0; args[j] != NULL; j++) {
                strncat(jobs_list[i].cmd, args[j], 255 - strlen(jobs_list[i].cmd) - 1);
                strncat(jobs_list[i].cmd, " ", 255 - strlen(jobs_list[i].cmd) - 1);
            }

            jobs_list[i].active = 1;
            printf("[%d] %d\n", jobs_list[i].id, jobs_list[i].pid);
            return;
        }
    }
}

// Helper to untrack a finished job
void remove_job(pid_t pid) {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs_list[i].active && jobs_list[i].pid == pid) {
            jobs_list[i].active = 0;
            return;
        }
    }
}

// Dummy handler to catch SIGINT and keep parent shell alive
void sigint_handler(int sig) {
    (void)sig;
    printf("\n");
}

// Handler to reap background processes and prevent zombies
void sigchld_handler(int sig) {
    (void)sig;
    int saved_errno = errno;
    pid_t pid;
    
    // WNOHANG forces waitpid to return immediately if no child has exited
    // We capture the returned PID to remove it from our active jobs list
    while ((pid = waitpid(-1, NULL, WNOHANG)) > 0) {
        remove_job(pid);
    }
    
    errno = saved_errno;
}

void init_signals(void) {
    struct sigaction sa;
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, NULL);
    signal(SIGTSTP, SIG_IGN);

    // Ignore terminal control signals so tcsetpgrp() doesn't suspend harish
    signal(SIGTTOU, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);

    struct sigaction sa_chld;
    sa_chld.sa_handler = sigchld_handler;
    sigemptyset(&sa_chld.sa_mask);
    sa_chld.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa_chld, NULL);
}

// Helper to execute a single command (handles I/O redirection internally)
static void execute_single_command(char **args, int bg) {
    (void)bg; // Parameter no longer needed inside child
    
    // Put child into its own process group
    setpgid(0, 0);

    // Always restore default signals so commands respond to signals when in foreground
    signal(SIGINT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);

    int i = 0;
    int redirect_idx = -1;

    while (args[i] != NULL) {
        if (strcmp(args[i], ">") == 0) {
            int fd = open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) { perror("harish"); exit(EXIT_FAILURE); }
            dup2(fd, STDOUT_FILENO);
            close(fd);
            if (redirect_idx == -1) redirect_idx = i;
        }
        else if (strcmp(args[i], ">>") == 0) {
            int fd = open(args[i+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0) { perror("harish"); exit(EXIT_FAILURE); }
            dup2(fd, STDOUT_FILENO);
            close(fd);
            if (redirect_idx == -1) redirect_idx = i;
        }
        else if (strcmp(args[i], "<") == 0) {
            int fd = open(args[i+1], O_RDONLY);
            if (fd < 0) { perror("harish"); exit(EXIT_FAILURE); }
            dup2(fd, STDIN_FILENO);
            close(fd);
            if (redirect_idx == -1) redirect_idx = i;
        }
        i++;
    }

    if (redirect_idx != -1) {
        args[redirect_idx] = NULL;
    }

    signal(SIGINT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);

    if (execvp(args[0], args) == -1) {
        perror("harish");
    }
    exit(EXIT_FAILURE);
}

// Executes commands connected by pipes (|) and returns last command's exit code
int execute_pipeline(char **args, int bg) {
    int i = 0;
    int num_cmds = 0;

    while (args[i] != NULL) {
        if (i == 0 || strcmp(args[i-1], "|") == 0) {
            num_cmds++;
        }
        i++;
    }

    char ***cmds = malloc(num_cmds * sizeof(char**));
    int cmd_idx = 0;
    cmds[cmd_idx++] = &args[0];

    i = 0;
    while (args[i] != NULL) {
        if (strcmp(args[i], "|") == 0) {
            args[i] = NULL;
            cmds[cmd_idx++] = &args[i+1];
        }
        i++;
    }

    int pipefds[2 * (num_cmds - 1)];
    for (i = 0; i < (num_cmds - 1); i++) {
        if (pipe(pipefds + i*2) < 0) {
            perror("harish: pipe error");
            free(cmds);
            return 1;
        }
    }

    pid_t *pids = malloc(num_cmds * sizeof(pid_t));

    for (i = 0; i < num_cmds; i++) {
        pids[i] = fork();
        if (pids[i] == 0) {
            if (i != 0) {
                if (dup2(pipefds[(i - 1) * 2], STDIN_FILENO) < 0) {
                    perror("harish");
                    exit(EXIT_FAILURE);
                }
            }

            if (i != num_cmds - 1) {
                if (dup2(pipefds[i * 2 + 1], STDOUT_FILENO) < 0) {
                    perror("harish");
                    exit(EXIT_FAILURE);
                }
            }

            for (int j = 0; j < 2 * (num_cmds - 1); j++) {
                close(pipefds[j]);
            }

            execute_single_command(cmds[i], bg);
        } else if (pids[i] < 0) {
            perror("harish: fork error");
            free(cmds);
            free(pids);
            return 1;
        }
    }

    for (i = 0; i < 2 * (num_cmds - 1); i++) {
        close(pipefds[i]);
    }

    int last_status = 0;
    if (!bg) {
        for (i = 0; i < num_cmds; i++) {
            int status;
            waitpid(pids[i], &status, WUNTRACED);
            if (i == num_cmds - 1) {
                if (WIFEXITED(status)) last_status = WEXITSTATUS(status);
                else last_status = 1;
            }
        }
    } else {
        add_job(pids[num_cmds - 1], cmds[0]);
    }

    free(cmds);
    free(pids);
    return last_status;
}

// Executes a single command unit (pipeline or standalone) and returns exit status
static int execute_subcommand(char **args) {
    if (args[0] == NULL) return 0;

    // Built-in exit signal
    if (strcmp(args[0], "exit") == 0) return -999;
    
    if (strcmp(args[0], "help") == 0) {
        printf("harish - A custom shell for SDE placements\n");
        printf("Built-in commands: cd, help, exit, jobs, fg\n");
        return 0;
    }

    if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL) {
            fprintf(stderr, "harish: expected argument to \"cd\"\n");
            return 1;
        } else {
            if (chdir(args[1]) != 0) {
                perror("harish");
                return 1;
            }
        }
        return 0;
    }

    if (strcmp(args[0], "jobs") == 0) {
        for (int i = 0; i < MAX_JOBS; i++) {
            if (jobs_list[i].active) {
                printf("[%d] %d Running\t%s\n", jobs_list[i].id, jobs_list[i].pid, jobs_list[i].cmd);
            }
        }
        return 0;
    }

    if (strcmp(args[0], "fg") == 0) {
        if (args[1] == NULL) {
            fprintf(stderr, "harish: expected job id\n");
            return 1;
        }
        
        int jid = atoi(args[1]);
        pid_t target_pid = -1;
        
        for (int i = 0; i < MAX_JOBS; i++) {
            if (jobs_list[i].active && jobs_list[i].id == jid) {
                target_pid = jobs_list[i].pid;
                printf("%s\n", jobs_list[i].cmd);
                break;
            }
        }

        if (target_pid != -1) {
            tcsetpgrp(STDIN_FILENO, target_pid);

            int status;
            waitpid(target_pid, &status, WUNTRACED);

            tcsetpgrp(STDIN_FILENO, getpgrp());
            remove_job(target_pid);
            return WIFEXITED(status) ? WEXITSTATUS(status) : 0;
        } else {
            fprintf(stderr, "harish: no such job\n");
            return 1;
        }
    }

    // Check for background execution '&'
    int bg = 0;
    int last_idx = 0;
    while (args[last_idx] != NULL) last_idx++;
    
    if (last_idx > 0 && strcmp(args[last_idx - 1], "&") == 0) {
        bg = 1;
        args[last_idx - 1] = NULL;
    }

    // Check if pipeline is present
    int i = 0;
    int has_pipe = 0;
    while (args[i] != NULL) {
        if (strcmp(args[i], "|") == 0) {
            has_pipe = 1;
            break;
        }
        i++;
    }

    if (has_pipe) {
        return execute_pipeline(args, bg);
    }

    // Single command execution
    pid_t pid = fork();
    if (pid == 0) {
        execute_single_command(args, bg);
    } else if (pid < 0) {
        perror("harish");
        return 1;
    } else {
        setpgid(pid, pid);

        if (!bg) {
            tcsetpgrp(STDIN_FILENO, pid);

            int status;
            do {
                waitpid(pid, &status, WUNTRACED);
            } while (!WIFEXITED(status) && !WIFSIGNALED(status));

            tcsetpgrp(STDIN_FILENO, getpgrp());

            if (WIFEXITED(status)) return WEXITSTATUS(status);
            return 1;
        } else {
            add_job(pid, args);
            return 0;
        }
    }

    return 0;
}
// Top-level execution handler for logical operator chaining (&&, ||)
int execute(char **args) {
    if (args[0] == NULL) return 1;

    int i = 0;
    int cmd_start = 0;
    int last_status = 0;
    int execute_next = 1;

    while (args[i] != NULL) {
        if (strcmp(args[i], "&&") == 0 || strcmp(args[i], "||") == 0) {
            char *op = args[i];
            args[i] = NULL; // Terminate current subcommand arguments

            if (execute_next) {
                last_status = execute_subcommand(&args[cmd_start]);
                if (last_status == -999) return 0; // Shell exit requested
            }

            if (strcmp(op, "&&") == 0) {
                execute_next = (last_status == 0);
            } else if (strcmp(op, "||") == 0) {
                execute_next = (last_status != 0);
            }

            cmd_start = i + 1;
        }
        i++;
    }

    // Execute final subcommand in chain
    if (execute_next && args[cmd_start] != NULL) {
        last_status = execute_subcommand(&args[cmd_start]);
        if (last_status == -999) return 0;
    }

    return 1;
}
