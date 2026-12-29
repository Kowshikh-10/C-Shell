#include "processes.h"
#define COLOR_RESET "\033[0m"
#define COLOR_RED   "\033[31m"

extern BgProcess bg_processes[MAX_BG_PROCS];
extern int bg_count;
extern int foreground_pgid;

int in_job = 0;           /* 1 in a forked child that is running a job */
static int terminal = -1; /* stays -1 when input does not come from a terminal */

/* Called once at startup */
void init_job_control(void)
{
    /* Keep our own copy of the terminal, because < replaces stdin */
    if (isatty(STDIN_FILENO)) terminal = fcntl(STDIN_FILENO, F_DUPFD_CLOEXEC, 10);
    signal(SIGTTOU, SIG_IGN); /* or the shell is stopped when it takes the terminal back */
    signal(SIGCHLD, handle_sigchld);
}

/* Fork a job. Every job gets its own process group, named after its first
   process, so Ctrl+C, Ctrl+Z, fg and bg reach the whole job but not the shell. */
pid_t fork_job(int foreground)
{
    int own_group = !foreground || terminal != -1;
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0) {
        in_job   = 1;
        bg_count = 0;
        __fpurge(stdin); /* or exit() rewinds a script the shell is still reading */
        if (own_group) setpgid(0, 0);
        if (foreground && terminal != -1) tcsetpgrp(terminal, getpid());
        signal(SIGINT,  SIG_DFL);
        signal(SIGTSTP, SIG_DFL);
        signal(SIGTTOU, SIG_DFL);
        signal(SIGCHLD, SIG_DFL);
        sigchld_mask(SIG_UNBLOCK);
    } else if (pid > 0 && own_group) {
        setpgid(pid, pid); /* set on both sides, whichever runs first */
    }
    return pid;
}

/* Give a job the terminal and wait until it ends or is stopped with Ctrl+Z.
   Returns 1 if it was stopped; it is then on the job list. */
int run_in_foreground(pid_t pid, const char *command)
{
    int status = 0;
    foreground_pgid = pid;
    if (terminal != -1) tcsetpgrp(terminal, pid);
    kill(-pid, SIGCONT);
    waitpid(pid, &status, terminal != -1 ? WUNTRACED : 0);
    if (terminal != -1) tcsetpgrp(terminal, getpgrp());
    foreground_pgid = -1;

    if (WIFSTOPPED(status) || (WIFSIGNALED(status) && WTERMSIG(status) == SIGINT))
        printf("\n"); /* move off the line showing ^Z or ^C */
    if (!WIFSTOPPED(status)) return 0;
    add_job(pid, command, stopped);
    return 1;
}

void fg(int job_num)
{
    if (job_num < 1 || job_num > bg_count) {
        printf(COLOR_RED "fg: no such job: %d\n" COLOR_RESET, job_num);
        return;
    }
    /* Off the list while it runs here; Ctrl+Z puts it back */
    sigchld_mask(SIG_BLOCK);
    BgProcess job = bg_processes[job_num - 1];
    remove_job(job_num - 1);
    remove_p(job.pid);
    sigchld_mask(SIG_UNBLOCK);
    run_in_foreground(job.pid, job.command);
}

void bg(int job_num)
{
    if (job_num < 1 || job_num > bg_count) {
        printf(COLOR_RED "bg: no such job: %d\n" COLOR_RESET, job_num);
        return;
    }
    BgProcess *job = &bg_processes[job_num - 1];
    kill(-job->pid, SIGCONT);
    update_p(job->pid, running);
    printf("[%d] %s resumed in background\n", job_num, job->command);
}
