
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sched.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <limits.h>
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

static int setup_rootfs(const char *rootfs)
{
    // Make rootfs a mount point
    if (mount(rootfs, rootfs, NULL, MS_BIND | MS_REC, NULL) < 0) {
        perror("mount rootfs");
        return -1;
    }

    // Enter the new root filesystem
    if (chdir(rootfs) < 0) {
        perror("chdir rootfs");
        return -1;
    }

    // Replace the current root with rootfs
    if (syscall(SYS_pivot_root, ".", "oldroot") < 0) {
        perror("pivot_root");
        return -1;
    }

    // Move into the new root
    if (chdir("/") < 0) {
        perror("chdir /");
        return -1;
    }

    // Detach the old root filesystem
    if (umount2("/oldroot", MNT_DETACH) < 0) {
        perror("umount oldroot");
        return -1;
    }

    // Remove the old-root mountpoint
    if (rmdir("/oldroot") < 0) {
        perror("rmdir oldroot");
        return -1;
    }

    // Mount procfs inside the new root
    if (mount("proc", "/proc", "proc",
              MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL) < 0) {
        perror("mount /proc");
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    char rootfs[PATH_MAX];
    char project_dir[PATH_MAX];

    if (argc < 3 || strcmp(argv[1], "run") != 0) {
        fprintf(stderr,
                "Usage: %s run <command> [arguments...]\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    // Find the project directory
    if (getcwd(project_dir, sizeof(project_dir)) == NULL) {
        perror("getcwd");
        return EXIT_FAILURE;
    }

    // Construct the rootfs path
    if (snprintf(rootfs, sizeof(rootfs), "%s/rootfs",
                 project_dir) >= (int)sizeof(rootfs)) {
        fprintf(stderr, "rootfs path is too long\n");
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

            // Prepare and enter the new root filesystem
            if (setup_rootfs(rootfs) < 0) {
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
