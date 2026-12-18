/*
 * data_copy.c - read/write 的可靠循环封装。
 * write_all() 解决一次 write 可能只写一部分的问题；copy_data() 循环读到 EOF。
 * 这两个函数都不关闭调用者传入的 fd，遵守“谁 open 谁 close”。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>

int write_all(const void *buf, ssize_t count, int fd)
{
    const unsigned char *data = buf;
    ssize_t total = 0;

    if (buf == NULL || count < 0) {
        fprintf(stderr, "write_all: 参数无效\n");
        return -1;
    }

    /* data + total 指向尚未写出的第一个字节。 */
    while (total < count)
    {
        ssize_t n = write(fd, data + total, (size_t)(count - total));
    
        if (n == -1) {
            if (errno == EINTR)
                continue;
            perror("write");
            return -1;
        }
        if (n == 0) {
            fprintf(stderr, "写入未取得进展\n");
            return -1;
        }

        total += n;
    }
    return 0;
} 

int copy_data(int src_fd, int dst_fd)
{
    unsigned char buf[4096];

    while (1)
    {
        ssize_t n = read(src_fd, buf, sizeof(buf));

        if (n == -1) {
            if (errno == EINTR)
                continue;
            perror("read");
            return -1;
        }
        if (n == 0)
            break;

        if (write_all(buf, n, dst_fd) == -1)
            return -1;
    }

    return 0;
}

