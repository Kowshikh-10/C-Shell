#include "Neonate.h"
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/select.h>
#include <signal.h>

int stop = 0;
extern int foreground_pgid;

static int get_last_pid()
{
    FILE *file = fopen("/proc/loadavg", "r");
    if (!file) { perror("fopen"); return -1; }
    char buffer[1023];
    if (!fgets(buffer, sizeof(buffer), file)) { perror("fgets"); fclose(file); return -1; }
    fclose(file);
    char *last_field = strrchr(buffer, ' ');
    if (!last_field) {
        fprintf(stderr, "Failed to find the last field in /proc/loadavg\n");
        return -1;
    }
    last_field++;
    int pid;
    if (sscanf(last_field, "%d", &pid) != 1) {
        fprintf(stderr, "Failed to parse PID from /proc/loadavg\n");
        return -1;
    }
    return pid;
}

static int set_terminal_mode(int fd, struct termios *old_termios)
{
    struct termios new_termios;
    if (tcgetattr(fd, old_termios) != 0) { perror("tcgetattr"); return -1; }
    new_termios = *old_termios;
    new_termios.c_lflag &= ~(ICANON | ECHO); /* Disable canonical mode and echo */
    if (tcsetattr(fd, TCSANOW, &new_termios) != 0) { perror("tcsetattr"); return -1; }
    return 0;
}

static void reset_terminal_mode(int fd, struct termios *old_termios)
{
    if (tcsetattr(fd, TCSANOW, old_termios) != 0) perror("tcsetattr");
}

static void neno(int interval)
{
    struct termios old_termios;
    if (set_terminal_mode(STDIN_FILENO, &old_termios) == -1) return;
    while (!stop) {
        int pid = get_last_pid();
        if (pid != -1) printf("%d\n", pid);
        else           printf("No PID found.\n");
        fflush(stdout);

        /* Wait for the interval, but react to 'x' at once. Linux select()
           leaves the time still to wait in "left". */
        struct timeval left = { interval, 0 };
        while (!stop && (left.tv_sec > 0 || left.tv_usec > 0)) {
            char c;
            fd_set read_fds;
            FD_ZERO(&read_fds);
            FD_SET(STDIN_FILENO, &read_fds);
            if (select(STDIN_FILENO + 1, &read_fds, NULL, NULL, &left) > 0)
                if (read(STDIN_FILENO, &c, 1) <= 0 || c == 'x') stop = 1;
        }
    }
    reset_terminal_mode(STDIN_FILENO, &old_termios);
}

int nenoate(int interval) { stop = 0; neno(interval); return EXIT_SUCCESS; }
