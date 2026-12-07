#ifndef MORFO_CHILD_H
#define MORFO_CHILD_H

/*
 * Runs a body in a forked child with stdin at /dev/null and stderr captured,
 * for what ends the process on purpose: the "unrepresentable size" path, and
 * in debug builds the asserts that guard preconditions.
 */
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>

typedef struct {
    bool exited;
    int exit_status;
    bool signalled;
    int signal_number;
    char stderr_text[1024];
} morfo_child_outcome;

static morfo_child_outcome morfo_child_run(void (*body)()) {
    morfo_child_outcome outcome = {.exited = false};
    int pipe_ends[2];
    if (pipe(pipe_ends) != 0) {
        return outcome;
    }
    fflush(stdout);
    fflush(stderr);
    const pid_t child = fork();
    if (child == 0) {
        dup2(pipe_ends[1], STDERR_FILENO);
        close(pipe_ends[0]);
        close(pipe_ends[1]);
        const int null_input = open("/dev/null", O_RDONLY);
        dup2(null_input, STDIN_FILENO);
        body();
        _exit(0);
    }
    close(pipe_ends[1]);
    size_t used = 0;
    ssize_t got;
    while (used < sizeof outcome.stderr_text - 1 &&
           (got = read(pipe_ends[0], outcome.stderr_text + used, sizeof outcome.stderr_text - 1 - used)) > 0) {
        used += (size_t)got;
    }
    close(pipe_ends[0]);
    int status = 0;
    waitpid(child, &status, 0);
    outcome.exited = WIFEXITED(status);
    outcome.exit_status = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    outcome.signalled = WIFSIGNALED(status);
    outcome.signal_number = WIFSIGNALED(status) ? WTERMSIG(status) : 0;
    return outcome;
}

#endif
