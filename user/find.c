#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

// 循环数组模拟队列
typedef struct {
    char buf[512];
} Node;
static Node cycle_arr[64];
static int pre = 0, aft = 1, mod = 512;

static void
cycle_push(char *path)
{
    Node node;
    memmove(node.buf, path, strlen(path));
    cycle_arr[aft] = node;
    aft = (aft + 1) % mod;
    //printf("aft: %d\n", aft);
}

static Node
cycle_pop()
{
    pre = (pre + 1) % mod;
    //printf("pre: %d\n", pre);
    return cycle_arr[pre];
}

static int 
cycle_empty()
{
    if ((pre + 1) % mod == aft) return 1;
    return 0;
}

static int 
cycle_full()
{
    if ((aft + 1) % mod == pre) return 1;
    return 0;
}

/*
 * 在实现上deepFind需要实现多叉树的层次遍历，不能看到有DIR的文件立刻递归下去
 * 这里我选择使用BFS: 队列
 */
void 
deepFind(char *filename)
{
    int fd;
    char buf[512], *p;
    struct dirent de;
    struct stat st;
    
    while (!cycle_empty()) {
        Node node = cycle_pop();

        // 一定要先open才能read
        if((fd = open(node.buf, 0)) < 0){  // node.path一定是目录的路径名称
            fprintf(2, "find: cannot open %s\n", node.buf);
            return;
        }

        if(strlen(node.buf) + 1 + DIRSIZ + 1 > sizeof buf){
            fprintf(2, "find: path too long\n");
            exit(1);
        }

        strcpy(buf, node.buf);
        p = buf + strlen(buf);
        if (*p != '/') *p++ = '/';

        while (read(fd, &de, sizeof(de)) == sizeof(de)) {
            if(de.inum == 0)
                continue;

            // 接下来我需要得到文件的完整路径，从而能够通过stat打开文件
            // 从而查看到文件的类型，我只对比类型为files且名字与filename相同的文件
            memmove(p, de.name, DIRSIZ);
            p[DIRSIZ] = 0;

            if(stat(buf, &st) < 0){
                printf("find: cannot stat %s\n", buf);
                continue;
            }

            if (st.type == T_FILE) {
                if (strcmp(filename, de.name) == 0) 
                    printf("%s\n", buf);
            } else if (st.type == T_DIR) {
                if (cycle_full()) {
                    fprintf(2, "find: cycle_arr is full\n");
                    exit(1);
                }
                if (strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0) continue;
                cycle_push(buf);
            }
        }

        close(fd);
    }
}

void
find(char *path, char *filename)
{
    int fd;
    struct stat st;

    if((fd = open(path, 0)) < 0){
        fprintf(2, "find: cannot open %s\n", path);
        return;
    }

    if(fstat(fd, &st) < 0){
        fprintf(2, "ls: cannot stat %s\n", path);
        close(fd);
        return;
    }

    switch(st.type){
    case T_DEVICE:
    case T_FILE:
        fprintf(2, "find: path to find is need directory\n");
        break;

    case T_DIR:
        close(fd);  // 这里先关闭因为我需要在deepFind中再open一次
        cycle_push(path);
        deepFind(filename);
        break;
    }
}

int 
main(int argc, char *argv[])
{
    int i;

    if (argc < 2) {
        fprintf(2, "find's args is too few\n");
        exit(1);
    } else if (argc < 3) {
        find(".", argv[1]);
        exit(0);
    }

    for (i = 1; i < argc - 1; i++)
        find(argv[i], argv[argc - 1]);

    exit(0);
}

