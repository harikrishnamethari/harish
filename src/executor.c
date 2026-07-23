#include "../include/shell.h"
#include <fcntl.h>  // Required for open() and O_ flags

int execute(char **args) {
    if (args[0] == NULL) {
        // An empty command was entered
        return 1;
    }

    // --- Built-in Commands ---
    if (strcmp(args[0], "exit") == 0) {
        return 0; // Returning 0 breaks the REPL loop in main
    }

    if (strcmp(args[0], "help") == 0) {
        printf("harish - A simple custom shell\n");
        printf("Type program names and arguments, and hit enter.\n");
        printf("Built-in commands: cd, help, exit\n");
        return 1;
    }

    if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL) {
            fprintf(stderr, "harish: expected argument to \"cd\"\n");
        } else {
            if (chdir(args[1]) != 0) {
                perror("harish");
            }
        }
        return 1;
    }

    // --- System Commands ---
    pid_t pid = fork();

    if (pid == 0) {
	// CHILD PROCESS
        
        int i = 0;
        int redirect_idx = -1; // To remember where to cut off the arguments
        
        // Scan for redirection symbols
        while (args[i] != NULL) {
            if (strcmp(args[i], ">") == 0) {
                // Open file for writing (Create if doesn't exist, truncate if it does)
                int fd = open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) { perror("harish"); exit(EXIT_FAILURE); }
                dup2(fd, STDOUT_FILENO); // Replace standard output with the file
                close(fd);
                if (redirect_idx == -1) redirect_idx = i;
            } 
            else if (strcmp(args[i], ">>") == 0) {
                // Open file for appending
                int fd = open(args[i+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
                if (fd < 0) { perror("harish"); exit(EXIT_FAILURE); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
                if (redirect_idx == -1) redirect_idx = i;
            } 
            else if (strcmp(args[i], "<") == 0) {
                // Open file for reading
                int fd = open(args[i+1], O_RDONLY);
                if (fd < 0) { perror("harish"); exit(EXIT_FAILURE); }
                dup2(fd, STDIN_FILENO); // Replace standard input with the file
                close(fd);
                if (redirect_idx == -1) redirect_idx = i;
            }
            i++;
        }

        // Truncate the args array so execvp doesn't try to process ">", "<", or filenames
        if (redirect_idx != -1) {
            args[redirect_idx] = NULL;
        }
	
	// Execute the program	
        if (execvp(args[0], args) == -1) {
            perror("harish");
        }
        exit(EXIT_FAILURE);
    } else if (pid < 0) {
        // Error forking
        perror("harish");
    } else {
        // Parent process: wait for the child to complete
        int status;
        do {
            waitpid(pid, &status, WUNTRACED);
        } while (!WIFEXITED(status) && !WIFSIGNALED(status));
    }

    return 1;
}
