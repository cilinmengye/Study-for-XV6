#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
    int p[2];   // p[0] read; p[1] write
    char buf[] = { '1' };
    int pid, uid;

    pipe(p);
    pid = fork();

    if (pid < 0) {  // error
        fprintf(2, "fork error\n");
        exit(1);
    } else if (pid == 0){    // child
        uid = getpid();
        read(p[0], buf, 1);
        printf("%d: received ping\n", uid);
        write(p[1], buf, 1);
    } else {
        uid = getpid();
        write(p[1], buf, 1);
        read(p[0], buf, 1);
        printf("%d: received pong\n", uid);
    }
    
    exit(0);
}

