#include "syscom.h"
#include "input.h"
#include "pipe.h"
#include "processes.h"
#define COLOR_RESET "\033[0m"
#define COLOR_RED   "\033[31m"

BgProcess bg_processes[MAX_BG_PROCS];
int bg_count = 0;

char *trimspe(char *str)
{
    char *end;
    while (isspace((char)*str)) str++;
    if (*str == 0) return str;
    end = str + strlen(str) - 1;
    while (end > str && isspace((char)*end)) end--;
    *(end + 1) = '\0';
    return str;
}

void trim_newline(char *str) { str[strcspn(str, "\n")] = '\0'; }

/* how is SIG_BLOCK or SIG_UNBLOCK. Block it while the job list is being changed. */
void sigchld_mask(int how)
{
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGCHLD);
    sigprocmask(how, &set, NULL);
}

/* Put a job on the list used by fg/bg and on the one shown by activities */
void add_job(pid_t pid, const char *command, int state)
{
    if (bg_count >= MAX_BG_PROCS) {
        printf(COLOR_RED "Max background processes limit reached.\n" COLOR_RESET);
        return;
    }
    bg_processes[bg_count].pid = pid;
    snprintf(bg_processes[bg_count].command, sizeof(bg_processes[bg_count].command), "%s", command);
    bg_count++;
    add_p(pid, command, state);
}

void remove_job(int index)
{
    for (int j = index; j < bg_count - 1; j++)
        bg_processes[j] = bg_processes[j + 1];
    bg_count--;
}

/* Report background jobs that have ended. Only jobs on the list are waited for,
   so this never takes the exit status of a foreground command. */
void handle_sigchld(int sig)
{
    (void)sig;
    int saved_errno = errno;
    for (int i = 0; i < bg_count; i++) {
        int status;
        pid_t pid = bg_processes[i].pid;
        if (waitpid(pid, &status, WNOHANG) <= 0) continue;
        printf("\n%s exited %s (%d)\n", bg_processes[i].command,
               WIFEXITED(status) ? "normally" : "abnormally", pid);
        remove_job(i--);
    }
    fflush(stdout);
    errno = saved_errno;
}

static void run_background(char **args, char *command)
{
    if (bg_count >= MAX_BG_PROCS) {
        printf(COLOR_RED "Max background processes limit reached.\n" COLOR_RESET);
        return;
    }
    sigchld_mask(SIG_BLOCK); /* the job must be on the list before it can end */
    pid_t pid = fork_job(0);
    if (pid == 0) {
        /* Plain programs run directly, so the PID printed is their own */
        if (strpbrk(command, "|<>") == NULL) execvp(args[0], args);
        execute_pipeline(command); /* pipes, redirection, built-ins */
        exit(EXIT_SUCCESS);
    } else if (pid > 0) {
        printf("%d\n", pid);
        add_job(pid, command, running);
    } else {
        perror("fork failed");
    }
    sigchld_mask(SIG_UNBLOCK);
}

void kill_all_bg_processes()
{
    signal(SIGCHLD, SIG_DFL); /* the handler would change the list during this loop */
    for (int i = 0; i < bg_count; i++) {
        kill(-bg_processes[i].pid, SIGKILL);
        waitpid(bg_processes[i].pid, NULL, 0);
    }
    bg_count = 0;
}

static void command(char *input)
{
    char copy[4096];
    strncpy(copy, input, 4095); copy[4095] = '\0';
    char *args[MAX_ARGS];
    char *token = strtok(copy, " \t");
    int argc = 0;
    while (token && argc < MAX_ARGS - 1) { args[argc++] = token; token = strtok(NULL, " \t"); }
    args[argc] = NULL;
    if (argc == 0) return;
    run_background(args, input);
}

void syscom(char *input)
{
    trim_newline(input);
    if (strcmp(input, "exit") == 0) { kill_all_bg_processes(); exit(0); }
    trimspe(input);
    int flag = (input[strlen(input) - 1] != '&');
    char *bg_commands[MAX_ARGS];
    int count = 0;
    char *bg_cmd = strtok(input, "&");
    while (bg_cmd != NULL) {
        bg_commands[count++] = trimspe(bg_cmd);
        bg_cmd = strtok(NULL, "&");
    }
    int last = count - 1;
    if (!flag) last++;
    for (int i = 0; i < last; i++) command(bg_commands[i]);
    if (flag) execute_pipeline(bg_commands[last]);
}
