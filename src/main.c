#include "../include/shell.h"

int main(void) {
    char *line;
    char **args;
    int status = 1;

    // Set up signal handling for the shell
    init_signals();

    while (status) {
        printf("harish> ");
        fflush(stdout); // Ensure prompt prints immediately after signal interrupts

        line = read_line();
        args = split_line(line);
        status = execute(args);

        free(line);
        free(args);
    }
    return EXIT_SUCCESS;
}
