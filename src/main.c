#include "../include/shell.h"

int main(int argc, char **argv) {
    char *line;
    char **args;
    int status = 1;

    // Run command loop
    while (status) {
        printf("mysh> ");
        line = read_line();
        args = split_line(line);
        status = execute(args);

        // Free dynamically allocated memory
        free(line);
        free(args);
    }

    return EXIT_SUCCESS;
}
