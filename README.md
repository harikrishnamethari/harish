# harish — Custom Unix-like Shell in C

A lightweight, POSIX-compliant Unix shell built from scratch in **C**. This project demonstrates fundamental **Operating Systems** concepts including process lifecycle management, inter-process communication (IPC), file descriptor manipulation, signal handling, terminal job control, and shell parsing.

---

## Features

- **Process Lifecycle Management**
  - Executes external commands using `fork()`, `execvp()`, and `waitpid()`.
  - Handles child process creation and termination.

- **I/O Redirection**
  - Supports:
    - `>` Output redirection
    - `>>` Append output
    - `<` Input redirection
  - Uses file descriptor duplication with `dup2()`.

- **Pipelines**
  - Supports multi-stage pipelines using `|`.
  - Connects commands through anonymous pipes.

- **Signal Handling**
  - Handles `SIGINT` (`Ctrl+C`) and `SIGTSTP` (`Ctrl+Z`).
  - Prevents accidental shell termination while allowing foreground processes to receive signals.

- **Background Execution**
  - Execute commands using `&`.
  - Maintains background job table.

- **Job Control**
  - Built-in commands:
    - `jobs`
    - `fg`
  - Uses process groups and terminal control.

- **Zombie Process Prevention**
  - Reaps terminated child processes using `SIGCHLD` with `waitpid(..., WNOHANG)`.

- **Logical Operators**
  - Supports:
    - `&&`
    - `||`
  - Performs short-circuit execution based on exit status.

- **Environment Variable Expansion**
  - Expands environment variables:
    ```bash
    echo $HOME
    echo $USER
    ```

- **Home Directory Expansion**
  - Expands `~` to the user's home directory.

---

## Technical Overview

| Feature | System Calls / APIs | OS Concept |
|----------|--------------------|------------|
| Command Execution | `fork()`, `execvp()`, `waitpid()` | Process Creation & Management |
| I/O Redirection | `open()`, `dup2()`, `close()` | File Descriptor Manipulation |
| Pipelines | `pipe()`, `dup2()` | Inter-Process Communication |
| Signal Handling | `sigaction()`, `signal()` | Signal Delivery |
| Background Jobs | `fork()`, `waitpid()` | Concurrent Process Execution |
| Job Control | `setpgid()`, `tcsetpgrp()` | Process Groups & Terminal Control |
| Zombie Prevention | `waitpid(..., WNOHANG)` | Child Process Reaping |
| Environment Expansion | `getenv()` | Environment Variables |

---

## Project Structure

```text
harish-shell/
├── Makefile
├── include/
│   └── shell.h
└── src/
    ├── main.c
    ├── parser.c
    └── executor.c
```

| File | Description |
|------|-------------|
| `main.c` | Shell entry point and interactive REPL |
| `parser.c` | Command parsing, tokenization, variable expansion |
| `executor.c` | Command execution, pipelines, redirection, job control |
| `shell.h` | Shared declarations and data structures |
| `Makefile` | Build configuration |

---

## Prerequisites

- GCC (C99 or later)
- GNU Make
- Linux or any POSIX-compliant operating system

---

## Build

Clone the repository:

```bash
git clone https://github.com/your-username/harish-shell.git
cd harish-shell
```

Compile:

```bash
make
```

Run:

```bash
./harish
```

---

## Usage

### Basic Commands

```bash
harish> ls -la
harish> pwd
harish> whoami
```

---

### Output Redirection

```bash
harish> ls > files.txt
```

Append output:

```bash
harish> echo Hello >> files.txt
```

---

### Input Redirection

```bash
harish> wc -l < files.txt
```

---

### Pipelines

```bash
harish> ls -la | grep ".c"
```

Multi-stage pipeline:

```bash
harish> cat include/shell.h | grep execute | wc -l
```

---

### Background Execution

```bash
harish> sleep 100 &
```

Output:

```text
[1] 8492
```

---

### Job Control

List jobs:

```bash
harish> jobs
```

Example:

```text
[1] 8492 Running    sleep 100
```

Bring a job to the foreground:

```bash
harish> fg 1
```

---

### Logical Operators

Execute the second command only if the first succeeds:

```bash
harish> make && ./harish
```

Execute fallback command if the first fails:

```bash
harish> ls non_existent_file || echo "Fallback executed"
```

---

### Environment Variables

```bash
harish> echo $HOME
harish> echo $USER
```

---

### Home Directory Expansion

```bash
harish> cd ~
harish> cd ~/Projects
```

---

## Example Session

```text
harish> ls
Makefile include src

harish> ls > files.txt

harish> wc -l < files.txt
3

harish> cat files.txt | grep src
src

harish> sleep 30 &
[1] 7423

harish> jobs
[1] 7423 Running    sleep 30

harish> fg 1
sleep 30
^C

harish> echo $USER
harish

harish> pwd
/home/harish
```

---

## Concepts Demonstrated

- Process Creation
- Process Scheduling
- Process Groups
- Terminal Control
- Inter-Process Communication
- File Descriptor Management
- Signal Handling
- Shell Parsing
- Environment Variable Expansion
- Job Control
- Zombie Process Handling

---

## Future Improvements

- Command history
- Persistent history file
- Reverse search (`Ctrl+R`)
- Auto-completion using `readline`
- Quoted string parsing
- Wildcard (`*`) expansion
- Subshells
- Command substitution
- Alias support
- Shell scripting support

---

## Resume Bullet Points

* **Custom Unix Shell (C):** Built a POSIX-compliant shell using `fork()`, `execvp()`, and `waitpid()` for process creation, execution, and state synchronization.
* **IPC & I/O Redirection:** Implemented multi-stage pipelines (`pipe`) and manipulated file descriptor tables (`dup2`, `open`) for standard stream redirection.
* **Signal Handling & Job Control:** Configured asynchronous signal handling (`sigaction`) and process group management (`tcsetpgrp`, `setpgid`) to support background execution (`&`, `jobs`, `fg`) and prevent zombie process leaks.
* **Parser & Dynamic Execution:** Engineered a tokenizing parser supporting variable expansion (`getenv`), tilde resolution, and conditional command branching (`&&`, `||`).

---

## License

This project is intended for educational purposes to demonstrate Unix/Linux Operating Systems concepts and low-level systems programming in C.
