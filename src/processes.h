#ifndef PROCESSES_H
#define PROCESSES_H

#include <stdio.h>
#include <stdlib.h>
#include <stdio_ext.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <termios.h>
#include "syscom.h"
#include "activites.h"
#include "display.h"

extern int in_job;

void init_job_control(void);
pid_t fork_job(int foreground);
int run_in_foreground(pid_t pid, const char *command);
void fg(int job_num);
void bg(int job_num);

#endif
