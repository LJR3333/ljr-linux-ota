/*
 * crc32.c - 可流式计算的标准 CRC-32（多项式反射值 0xEDB88320）。
 * crc32_file() 负责整个路径；crc32_fd() 从已有 fd 的当前位置算到 EOF。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
static uint32_t crc32_update(uint32_t crc,
                             const unsigned char *buf,
                             size_t len)
{
    /* 每读入一个字节，再逐位更新 8 次 CRC寄存器。 */
    for (size_t i = 0; i < len; i++) {
        crc ^= buf[i];

        for (int bit = 0; bit < 8; bit++) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xEDB88320u;
            else
                crc >>= 1;
        }
    }

    return crc;
}
int crc32_file(const char *path, uint32_t *out_crc)
{  
    if (path == NULL || out_crc == NULL) {
        fprintf(stderr, "crc32_file: 参数为空\n");
        return -1;
    }
    uint32_t crc = 0xFFFFFFFFu;
    unsigned char buf[4096];
     int fd=open(path,O_RDONLY);
    if (fd ==-1)
    {
        perror("open");
        return -1;
    }
     
     while(1)
    {
     ssize_t n1 = read(fd, buf, sizeof(buf));
    if (n1==-1)
    {
         perror("read");
         
         close(fd);
        return -1;
    }
    if(n1==0)
    {
       break; 
    }
    crc=crc32_update(crc,buf,(size_t)n1);
    }
    crc ^= 0xFFFFFFFFu;
    *out_crc = crc;
    
    close(fd);
    return 0;
}
int crc32_fd(int fd, uint32_t *out_crc)
{  
    /* 不主动 lseek：调用者决定从文件哪一处开始计算。 */
    if (out_crc == NULL) {
        fprintf(stderr, "crc32_fd: 输出指针为空\n");
        return -1;
    }
    uint32_t crc = 0xFFFFFFFFu;
    unsigned char buf[4096];
    
     
     while(1)
    {
     ssize_t n1 = read(fd, buf, sizeof(buf));
    if (n1==-1)
    {
         perror("read");
         
         /* fd 属于调用者；失败时也不能在这里擅自关闭。 */
        return -1;
    }
    if(n1==0)
    {
       break; 
    }
    crc=crc32_update(crc,buf,(size_t)n1);
    }
    crc ^= 0xFFFFFFFFu;
    *out_crc = crc;
    
    
    return 0;
}
