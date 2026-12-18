#ifndef DATA_COPY_H
#define DATA_COPY_H

#include <sys/types.h>

/* 从 src_fd 当前偏移复制到 EOF，写入 dst_fd 当前偏移。 */
int copy_data(int src_fd,int dst_fd);

/* 处理 write() 短写，直到 n 字节全部写完。成功 0，失败 -1。 */
int write_all(const void *buf, ssize_t count, int fd);

#endif
