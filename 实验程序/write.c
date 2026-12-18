/*
 * write 入门实验。
 * 创建/截断 write.txt 并写入 5 字节 "hello"。
 * O_TRUNC 表示每次运行先清空旧内容，而不是追加第二个 hello。
 * 注意：这是早期练习，当前代码在检查 fd 前就调用了 write，顺序应在复习时修正。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
int main ()
{
    int fd=open("write.txt", O_WRONLY | O_CREAT | O_TRUNC,0644);
    ssize_t n = write(fd, "hello", 5);
    if (fd==-1)
    {
        perror("open");
        return 1;
    }
    if (n==-1)
    {
         perror("write");
        return 1;
    }
    printf("fd=%d",fd);
    printf("n=%ld",n);
    close(fd);
    return 0;
}
