# msh: a mini shell in C

`msh` is a small Linux shell written to learn how shells work: process creation,
signals, pipes, exit statuses and job control.

## Features

- Runs external commands, searching your `PATH`
- Customizable prompt using `PS1`
- Special variables `$?`, `$$` and `$SHELL`
- Built-in commands: `exit`, `cd`, `pwd`, `jobs`, `fg`, `bg`
- Pipelines with any number of commands
- Background jobs with `&`
- `Ctrl+C` and `Ctrl+Z` for the foreground program

## Getting started

You need Linux, `gcc` and `make`.

```bash
git clone <your-repository-url>
cd <repository-folder>
make
./msh
```

To remove the build files, run `make clean`.

## Usage

### Running commands

```
msh> ls -l /tmp
msh> ls -l /dev | grep tty | wc -l
```

### Changing the prompt

```
msh> PS1=hello>
hello>PS1=msh>
msh>
```

Do not put spaces around `=`. `PS1 = hello` is treated as a normal command.
The new prompt cannot contain spaces.

### Special variables

| Variable | Meaning                              |
|----------|--------------------------------------|
| `$?`     | Exit status of the last command      |
| `$$`     | Process ID of msh                    |
| `$SHELL` | Full path of the msh executable      |

```
msh> abc
abc: command not found
msh> echo $?
127
```

### Built-in commands

| Command    | What it does                                        |
|------------|-----------------------------------------------------|
| `cd [dir]` | Change directory. With no argument, go to `HOME`    |
| `pwd`      | Print the current directory                         |
| `jobs`     | List background and stopped jobs                    |
| `fg [pid]` | Bring a job to the foreground (default: latest job) |
| `bg [pid]` | Resume a stopped job in the background (default: latest stopped job) |
| `exit`     | Leave msh                                           |

### Job control

```
msh> sleep 50
^Z
[1] Stopped    pid 4210    sleep 50
msh> bg
[1] 4210    sleep 50
msh> jobs
[1] 4210 Running    sleep 50
msh> fg
sleep 50
^C
msh>
```

When a background job ends, msh prints its exit status:

```
[1] 4215 exited with status 0    sleep 5 &
```

### Keyboard shortcuts

| Keys     | Effect                                               |
|----------|------------------------------------------------------|
| `Ctrl+C` | Interrupt the foreground program, or get a new prompt |
| `Ctrl+Z` | Stop the foreground program                          |
| `Ctrl+D` | Exit msh (on an empty line)                          |

## Project structure

| File         | Purpose                                      |
|--------------|----------------------------------------------|
| `msh.h`      | Structures and function declarations         |
| `main.c`     | Startup and main loop                        |
| `input.c`    | Prompt, line reading and word splitting      |
| `execute.c`  | `PS1`, pipes, `fork` and `exec`              |
| `builtins.c` | Built-in commands                            |
| `jobs.c`     | Job list, waiting, `fg`, `bg`, `jobs`        |
| `signals.c`  | Signal setup and handlers                    |
| `Makefile`   | Build rules                                  |

## How it works

1. msh reads a line and splits it at `|`, then at spaces and tabs.
2. A single built-in runs inside msh. Other commands run in child processes
   created with `fork()` and `execvp()`.
3. A pipeline of N commands uses N-1 pipes, connected with `dup2()`.
4. Each job has its own process group. The foreground group is given the
   terminal with `tcsetpgrp()`, so keyboard signals reach it instead of msh.
5. Signal handlers only set flags. msh waits for input with `pselect()` and
   handles the flags safely outside the handlers.

## Limitations

- No quotes, redirection (`<`, `>`), `;`, `&&` or wildcards
- `$?`, `$$` and `$SHELL` work only as separate words
- No command history, tab completion or arrow-key editing
- If a background job finishes while you are typing, the typed text is not
  shown again, but it is still there