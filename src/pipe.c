#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "io.h"
#include "processes.h"
extern char *fore;
#define COLOR_RESET "\033[0m"
#define COLOR_RED   "\033[31m"

void trim_whitespace(char *str)
{
    while (*str == ' ' || *str == '\t') str++;
    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t')) { *end = '\0'; end--; }
}

static int validate_input(const char *input)
{
    int len = strlen(input);
    if (input[0] == '|' || input[len - 1] == '|') return 0;
    for (int i = 0; i < len - 1; i++)
        if (input[i] == '|' && input[i + 1] == '|') return 0;
    return 1;
}

void execute_pipeline(char *input)
{
    if (fore) strcpy(fore, input);

    if (strchr(input, '|') == NULL) {
        execute_com(input);
        return;
    }

    if (!validate_input(input)) {
        fprintf(stderr, COLOR_RED "Invalid use of pipe: missing command on one side of the pipe\n" COLOR_RESET);
        return;
    }

    /* The pipeline runs in a child of its own, so it is one job for fg and bg */
    if (!in_job) {
        pid_t job = fork_job(1);
        if (job == -1) { perror("fork"); return; }
        if (job > 0)   { run_in_foreground(job, fore); return; }
    }

    char *commands[1024];
    int cmd_count = 0;
    char *token = strtok(input, "|");
    while (token != NULL && cmd_count < 1024) {
        commands[cmd_count++] = token;
        token = strtok(NULL, "|");
    }

    int pipe_fds[2 * cmd_count];
    pid_t pids[cmd_count];
    for (int i = 0; i < cmd_count - 1; i++) {
        if (pipe(pipe_fds + 2 * i) == -1) { perror("pipe"); exit(EXIT_FAILURE); }
    }

    /* Start every stage before waiting for any. A stage blocks when its pipe is
       full, so waiting for each in turn would hang on large output. */
    for (int i = 0; i < cmd_count; i++) {
        pids[i] = fork();
        if (pids[i] == -1) { perror("fork"); exit(EXIT_FAILURE); }
        if (pids[i] == 0) {
            if (i > 0)           dup2(pipe_fds[2*(i-1)],   STDIN_FILENO);
            if (i < cmd_count-1) dup2(pipe_fds[2*i+1],     STDOUT_FILENO);
            for (int j = 0; j < 2*(cmd_count-1); j++) close(pipe_fds[j]);
            execute_com(commands[i]);
            exit(EXIT_SUCCESS);
        }
    }

    /* A reader only sees end-of-file once every copy of the write end is closed */
    for (int j = 0; j < 2*(cmd_count-1); j++) close(pipe_fds[j]);
    for (int i = 0; i < cmd_count; i++) waitpid(pids[i], NULL, 0);
    exit(EXIT_SUCCESS);
}
