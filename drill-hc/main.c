// This is a minimal C wrapper for drill to avoid the need for a shell
// and reduce the exit code to 0 or 1.
// Dockerfile reference says that health checks should always return 0 or 1.
// Any other status code is reserved.
// See https://docs.docker.com/reference/dockerfile/#healthcheck
//
// drill exits 0 for any reply, even SERVFAIL, so also return 1 if the reply
// header it prints has an rcode other than NOERROR.

// for fdopen(), which -std=c2x hides
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    char* DRILL_ARGS[] = {"/usr/bin/drill", NULL};
    if (argc == 0) {
        argv = DRILL_ARGS;
    }
    else {
        argv[0] = DRILL_ARGS[0];
    }

    int fds[2];
    if (pipe(fds) == -1) {
        perror("Error calling pipe()");
        return 1;
    }

    switch (fork())
    {
    case -1:
        perror("Error calling fork()");
        return 1;

    case 0:
        if (dup2(fds[1], STDOUT_FILENO) == -1) {
            perror("Error calling dup2()");
            return 1;
        }
        close(fds[0]);
        close(fds[1]);
        execv(argv[0], argv);
        perror("Error calling execv() with drill");
        return 1;

    default:
        close(fds[1]);
        FILE *output = fdopen(fds[0], "r");
        if (output == NULL) {
            perror("Error calling fdopen()");
            return 1;
        }

        int bad_rcode = 0;
        char line[1024];
        while (fgets(line, sizeof(line), output) != NULL) {
            fputs(line, stdout);
            if (strncmp(line, ";; ->>HEADER<<-", 15) == 0
                && strstr(line, "rcode: NOERROR,") == NULL) {
                bad_rcode = 1;
            }
        }
        fclose(output);

        int status;
        if (wait(&status) == -1) {
            perror("Error calling wait()");
            return 1;
        }
        if (WIFEXITED(status)) {
            if (WEXITSTATUS(status) == 0 && !bad_rcode) {
                return 0;
            }
            else {
                return 1;
            }

        } else {
            fprintf(stderr, "drill process was terminated for unknown reason\n");
            return 1;
        }
    }
}
