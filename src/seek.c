#include "seek.h"
#define COLOR_RESET "\033[0m"
#define COLOR_RED   "\033[31m"
#define COLOR_BLUE  "\033[34m"
#define COLOR_GREEN "\033[32m"

static char first_match[4096];

static void seek_recursive(const char *base, const char *name,
                            int dirs, int files, int *found)
{
    DIR *dir = opendir(base);
    if (!dir) return;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;

        char fullpath[4096];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", base, entry->d_name);

        struct stat st, link;
        if (stat(fullpath, &st) == -1) continue;
        int is_link = lstat(fullpath, &link) == 0 && S_ISLNK(link.st_mode);

        int is_dir  = S_ISDIR(st.st_mode);
        int is_file = !is_dir;
        int match   = (strcmp(entry->d_name, name) == 0);

        if (dirs  && !is_dir)  goto recurse;
        if (files && !is_file) goto recurse;

        if (match) {
            if (++(*found) == 1) strcpy(first_match, fullpath);
            if (is_dir) printf(COLOR_BLUE  "%s\n" COLOR_RESET, fullpath);
            else        printf(COLOR_GREEN "%s\n" COLOR_RESET, fullpath);
        }

recurse:
        /* Not into links: one pointing back up would be searched again and again */
        if (is_dir && !is_link) seek_recursive(fullpath, name, dirs, files, found);
    }
    closedir(dir);
}

/* seek -e: go into the directory, or run the program, that was found first */
static void open_match(void)
{
    struct stat st;
    char *args[] = { first_match, NULL };
    if (stat(first_match, &st) == -1) return;
    if (S_ISDIR(st.st_mode)) {
        if (chdir(first_match) == -1) perror("seek");
    } else if (st.st_mode & S_IXUSR) {
        sys(args, 1); /* in a child, so the shell is still there afterwards */
    }
}

void seekl(int dirs, int files, int effective, char *path, char *search)
{
    int found = 0;
    seek_recursive(path, search, dirs, files, &found);
    if (found == 0)
        printf(COLOR_RED "No match found for '%s'\n" COLOR_RESET, search);
    else if (effective)
        open_match();
}
