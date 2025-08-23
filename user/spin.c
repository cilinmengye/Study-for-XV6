// spin.c  -- simple spin program for xv6
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
    int pid;
    char c;

    pid = fork();
    if (pid == 0) {
        // child prints '/'
        c = '/';
    } else {
        // parent prints backslash and reports pids
        printf("parent pid is %d, child is %d\n", getpid(), pid);
        c = '\\'; // backslash character
    }

    // busy loop: every 1,000,000 iterations print a character to stderr (fd 2)
    for (int i = 0; ; i++) {
        if ((i % 1000000) == 0)
            write(2, &c, 1);
    }

    // unreachable, but keep for form
    exit(0);
}

