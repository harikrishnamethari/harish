#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

// Parser functions
char *read_line(void);
char **split_line(char *line);

// Executor functions
int execute(char **args);
int execute_pipeline(char **args, int bg);
void init_signals(void);

#endif

