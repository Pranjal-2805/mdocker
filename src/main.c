
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sched.h>
#include <sys/mount.h>
#include <errno.h>
#include <string.h>

static int wait_for_child(pid_t pid)
{
    int status;

    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR)
            continue;

        perror("waitpid");
        return EXIT_FAILURE;
    }

    if (WIFEXITED(status))
        return WEXITSTATUS(status);

    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);

    return EXIT_FAILURE;
}

int main(int argc, char *argv[])
{
    if (argc < 3 || strcmp(argv[1], "run") != 0) {
        fprintf(stderr,
                "Usage: %s run <command> [arguments...]\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    // Create the outer child
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {

        // Create UTS, PID and mount namespaces
        if (unshare(CLONE_NEWUTS | CLONE_NEWPID | CLONE_NEWNS) < 0) {
            perror("unshare");
            _exit(EXIT_FAILURE);
        }

        // Prevent mount changes from propagating to the host
        if (mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) < 0) {
            perror("mount private");
            _exit(EXIT_FAILURE);
        }

        // Set isolated hostname
        if (sethostname("mdocker", 7) < 0) {
            perror("sethostname");
            _exit(EXIT_FAILURE);
        }

        // Create the process inside the new PID namespace
        pid_t container_pid = fork();

        if (container_pid < 0) {
            perror("fork inside PID namespace");
            _exit(EXIT_FAILURE);
        }

        if (container_pid == 0) {

            // Mount procfs inside the new mount namespace
            if (mount("proc", "/proc", "proc",
                      MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL) < 0) {
                perror("mount /proc");
                _exit(EXIT_FAILURE);
            }

            // Execute the requested command as PID 1
            execvp(argv[2], &argv[2]);

            perror("execvp");
            _exit(127);
        }

        // Wait for container init process
        _exit(wait_for_child(container_pid));
    }

    // Original parent waits for the container
    return wait_for_child(pid);
}

