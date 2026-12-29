#include "display.h"
#define COLOR_GREEN "\033[32m"
#define COLOR_BLUE  "\033[34m"
#define COLOR_RESET "\033[0m"

extern char b_dir[MAX_PATH_LENGTH];

static int hname(char *out, size_t size)
{
    struct utsname buff;
    if (uname(&buff) == 0) {
        snprintf(out, size, "%s", buff.nodename);
        return 1;
    }
    perror("uname");
    return -1;
}

void display(int t)
{
    (void)t; /* seconds the last command took; the prompt does not show it */
    char hostname[100];
    char cwd[MAX_PATH_LENGTH];
    struct passwd *pw = getpwuid(getuid());
    char *username = pw ? pw->pw_name : "?";

    if (hname(hostname, sizeof(hostname)) == -1) {
        perror("name");
        exit(EXIT_FAILURE);
    }
    if (getcwd(cwd, sizeof(cwd)) == NULL) strcpy(cwd, "?"); /* directory was deleted */

    /* "~" is the start directory and what is inside it, not one next to it
       whose name merely starts the same way */
    size_t len = strlen(b_dir);
    if (strncmp(cwd, b_dir, len) == 0 && (cwd[len] == '/' || cwd[len] == '\0')) {
        printf(COLOR_GREEN "%s@%s:" COLOR_BLUE "~%s $" COLOR_RESET,
               username, hostname, cwd + len);
    } else {
        printf(COLOR_GREEN "%s@%s: " COLOR_BLUE "%s $" COLOR_RESET,
               username, hostname, cwd);
    }
}
