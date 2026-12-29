
---

# C-Shell – Unix-Like Shell Implementation in C

## Project Overview

A fully-featured, modular Unix shell written in C, built from scratch over 10 days.
Emulates bash-like behaviour including process management, piping, I/O redirection,
signal handling, aliases, command logging, and custom utilities.

---

## Getting Started

### Compile

```bash
make
```

### Run

```bash
./a.out
```

### Clean

```bash
make clean
```

---

## Features

All source files are in `src/`.

| Feature | Files | Description |
|---------|-------|-------------|
| REPL Loop | `main.c`, `input.c` | Read-Eval-Print loop with semicolon-separated commands |
| Prompt | `display.c` | Coloured prompt: `username@hostname:~path $` |
| Navigation | `hop.c` | `hop` built-in like `cd`; supports `~`, `-`, absolute/relative paths |
| Directory Listing | `reveal.c` | `reveal [-l] [-a]` like `ls` |
| System Commands | `syscom.c` | Fork/exec wrapper for external commands |
| Background Jobs | `syscom.c` | `command &`; `&`-separated chains; pipes and redirection work here too |
| Job Control | `processes.c` | `fg <n>` and `bg <n>` for stopped/background jobs |
| Activity Tracking | `activites.c` | Linked-list of running/stopped processes; `activities` command |
| Process Info | `proclore.c` | `proclore [pid]` — reads `/proc/<pid>/` |
| I/O Redirection | `io.c` | `<`, `>`, `>>` via `dup2()` |
| Piping | `pipe.c` | Multi-stage: `cmd1 \| cmd2 \| cmd3 ...` |
| Signals | `signal.c`, `main.c` | Ctrl+C / Ctrl+Z act on the foreground job; `ping` command |
| Aliases | `aliases.c` | `myshrc.bashrc` loaded at startup |
| Command History | `log.c` | `log`, `log purge`, `log execute <n>` (max 15) |
| File Search | `seek.c` | `seek [-f] [-d] [-e] <name> [path]` |
| Neonate | `Neonate.c` | `neonate -n <sec>` — prints newest PID every N seconds until `x` or Ctrl+C |
| iMan | `iman.c` | `iMan <cmd>` — fetches the page from man.openbsd.org over a raw HTTP socket |

---

## Built-in Commands

```
hop  [path]                      change directory
reveal [-l] [-a]                 list directory
log / log purge / log execute N  command history
seek [-f/-d/-e] <name> [path]   filesystem search
proclore [pid]                   process information
activities                       list background/stopped jobs
fg <n>  /  bg <n>               foreground / resume background job
ping <pid> <sig>                 send signal
neonate -n <sec>                 monitor newest PID
iMan <cmd>                       fetch manual page
exit                             quit the shell
```

---

## Architecture

- **Modular**: each feature has its own `.c` / `.h` pair
- **REPL**: `main.c` drives the loop; `input.c` parses and dispatches
- **Piping**: `pipe.c` tokenises on `|`, creates N-1 pipe pairs, forks N children, and starts all of them before waiting, so large output cannot block the pipeline
- **I/O**: `io.c` uses `dup2()` before `execvp()`
- **Job control**: `processes.c` puts every job in its own process group (`setpgid`) and lends it the terminal (`tcsetpgrp`) while it is in the foreground. Ctrl+C and Ctrl+Z therefore reach that job only, not the shell or background jobs
- **Finished jobs**: a `SIGCHLD` handler reports them and prevents zombies
- **Aliases**: loaded at startup from `myshrc.bashrc`

---

## Limitations

- No quoting, wildcards (`*`) or variables (`$HOME`)
- `<`, `>` and `>>` need spaces around them; `2>` is not supported
- `&&` and `||` are not supported
- An alias must be the whole command line (`ll`, not `ll /usr`)

---

## Notes

- Tested on Linux (Ubuntu 22.04) with GCC 11
- Alias file: `myshrc.bashrc` in the shell's starting directory
