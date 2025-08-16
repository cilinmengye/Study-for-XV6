#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

/*
 * 函数名:
 * 从算法的事例图上看, 给我的感觉就像形成了一面墙一样处理来自父进程的write
 * 以及作为父进程write给自己的子进程
 * 
 * 参数:
 * root         判断是否为根进程，因为根进程的行为有点不同
 * fa_fid       与父进程相连接的管道读端口文件描述符
 * left_num     子进程read到父进程的首次素数
 * right_num    子进程首次筛出来的素数，需要write给其子进程
 *
 * 递归何时终结:
 * 进程通过从命名的无缓冲通道发送或接收值来进行通信。由于通道未缓冲，发送作会阻塞，直到值传输到接收方，从而提供同步机制。
 * read returns zero when the write-side of a pipe is closed.
 */
void 
wall(int root, int fa_fid, int left_num, int right_num)
{
    int i, p[2], pid, wstatus;
    int buf[1];

    if (pipe(p) < 0) {
        fprintf(2, "pipe error\n");
        exit(1);
    }

    pid = fork();

    if (pid < 0) {
        fprintf(2, "fork error\n");
        exit(1);
    } else if (pid == 0) {
        close(p[1]);    // 子进程不使用管道写端
        int have_primes = 0;
        
        read(p[0], buf, sizeof(int));
        printf("prime %d\n", buf[0]);
        left_num = buf[0];

        while (read(p[0], buf, sizeof(int)) > 0) {  // 为了缓冲, 否则递归将快速地不断调用pipe和fork
            right_num = buf[0];
            if (right_num % left_num != 0) {
                have_primes = 1;
                break;
            }
        }
        
        if (have_primes) wall(1, p[0], left_num, right_num);
    } else {
        if (root == 0) {
            close(p[0]);    // 并不使用管道的read端
            for (i = 2; i <= 35; i++) {
                buf[0] = i;
                write(p[1], buf, sizeof(int));
            }
            close(p[1]);    // 全部写完
            wait(&wstatus);
        } else {    // 先作为子进程处理来自父进程的write, 再作为父进程向子进程write
            close(p[0]);

            buf[0] = right_num;
            write(p[1], buf, sizeof(int));
        
            while (read(fa_fid, buf, sizeof(int)) > 0) {
                right_num = buf[0];
                if (right_num % left_num != 0) {
                    write(p[1], buf, sizeof(int));
                }
            }

            close(p[1]);    // 全部写完
            close(fa_fid);  // 全部从父进程读完
            wait(&wstatus);
        }
    }
}


int
main(int argc, char *argv[])
{
    wall(0, 0, 0, 0);

    exit(0);
}
