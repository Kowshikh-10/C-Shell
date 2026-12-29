#include "iman.h"
#define COLOR_RED   "\033[31m"
#define COLOR_RESET "\033[0m"

/* man.he.net, used before, now only answers over HTTPS */
#define MAN_HOST "man.openbsd.org"

/* Read until the server closes the connection. The caller frees the result. */
static char *read_reply(int fd)
{
    size_t used = 0, space = BUFFER_SIZE;
    char *reply = malloc(space);
    ssize_t nbytes;
    while ((nbytes = read(fd, reply + used, space - used - 1)) > 0) {
        used += nbytes;
        if (used == space - 1) {
            space *= 2;
            reply = realloc(reply, space);
        }
    }
    reply[used] = '\0';
    return reply;
}

static void print_utf8(unsigned code)
{
    if (code == 0xA0) code = ' '; /* non-breaking space */
    if (code < 0x80) {
        putchar(code);
    } else if (code < 0x800) {
        putchar(0xC0 | code >> 6);
        putchar(0x80 | (code & 0x3F));
    } else {
        putchar(0xE0 | code >> 12);
        putchar(0x80 | (code >> 6 & 0x3F));
        putchar(0x80 | (code & 0x3F));
    }
}

/* Print &lt; &#x2014; and the like as the character they stand for.
   Returns how much of str was used. */
static int print_entity(const char *str)
{
    static const char *names[] = { "&lt;", "&gt;", "&amp;", "&quot;" };
    unsigned code;
    int len = 0;
    for (int i = 0; i < 4; i++) {
        if (strncmp(str, names[i], strlen(names[i])) == 0) {
            putchar("<>&\""[i]);
            return strlen(names[i]);
        }
    }
    if (sscanf(str, "&#x%x;%n", &code, &len) == 1 && len > 0) {
        print_utf8(code);
        return len;
    }
    putchar('&');
    return 1;
}

/* Print the page without its HTML tags and with at most one empty line in a row */
static void print_text(const char *html)
{
    int newlines = 2;
    while (*html != '\0') {
        if (*html == '<') {
            html = strchr(html, '>');
            if (html == NULL) return;
            html++;
        } else if (*html == '&') {
            html += print_entity(html);
            newlines = 0;
        } else if (*html == '\n') {
            if (newlines < 2) putchar('\n');
            newlines++;
            html++;
        } else {
            putchar(*html++);
            newlines = 0;
        }
    }
}

void iman(char *command_name)
{
    char request[MAX_REQUEST_LEN];
    int request_len = snprintf(request, MAX_REQUEST_LEN,
        "GET /%s HTTP/1.0\r\nHost: " MAN_HOST "\r\nConnection: close\r\n\r\n", command_name);
    if (request_len >= MAX_REQUEST_LEN) {
        fprintf(stderr, "Request length too large: %d\n", request_len);
        return;
    }

    struct hostent *hostent = gethostbyname(MAN_HOST);
    if (hostent == NULL) { fprintf(stderr, "Error: gethostbyname(\"%s\")\n", MAN_HOST); return; }

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) { perror("socket"); return; }

    struct sockaddr_in address = { .sin_family = AF_INET, .sin_port = htons(80) };
    memcpy(&address.sin_addr, hostent->h_addr_list[0], hostent->h_length);
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("connect");
        close(fd);
        return;
    }

    int sent = 0;
    while (sent < request_len) {
        ssize_t nbytes = write(fd, request + sent, request_len - sent);
        if (nbytes == -1) { perror("write"); close(fd); return; }
        sent += nbytes;
    }
    char *reply = read_reply(fd);
    close(fd);

    /* The manual page is the <main> part of the reply */
    int found = strncmp(reply, "HTTP/1.", 7) == 0 && strncmp(reply + 8, " 200", 4) == 0;
    char *page = strstr(reply, "<main");
    char *end  = strstr(reply, "</main>");
    if (found && page != NULL && end != NULL) {
        *end = '\0';
        print_text(page);
    } else {
        printf(COLOR_RED "ERROR: No matches for %s command\n" COLOR_RESET, command_name);
    }
    free(reply);
}
