/*
 * make_header - 早期练习：只生成 20 字节 OTA包头，不附加固件负载。
 * 用法：./make_header firmware.bin header.bin
 * 完整打包流程请使用 make_package.c；本文件保留用于理解包头布局。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/stat.h>

#include "crc32.h"

static void put_u32_be(unsigned char *buf,uint32_t value)
{
    buf[0] = (value >> 24) & 0xFF;
    buf[1] = (value >> 16) & 0xFF;
    buf[2] = (value >> 8)  & 0xFF;
    buf[3] = value & 0xFF;
}
int main(int argc,char *argv[])
{
    if(argc != 3)
    {
        fprintf(stderr,"用法：%s 固件文件 输出头文件\n",argv[0]);
        return 1;
    }
    struct stat info;
    if(stat(argv[1],&info)==-1)
    {
        perror("stat firmware");
        return 1;
    }
    if(info.st_size<0 || (uint64_t)info.st_size > UINT32_MAX)
    {
        fprintf(stderr, "固件文件过大\n");
        return 1;
    }
    uint32_t crc;
    
    if(crc32_file( argv[1],  &crc)==-1)
    {
        return 1;
    }
    unsigned char header[20] = {'O', 'T', 'A', '1'};

    put_u32_be(header + 4, 1);                    // 包格式版本
    put_u32_be(header + 8, 1);                    // 固件版本
    put_u32_be(header + 12, (uint32_t)info.st_size);
    put_u32_be(header + 16, crc);
    int fd=open(argv[2],O_WRONLY | O_CREAT | O_TRUNC);
    if(fd==-1)
    {
        perror("open");
        return 1;
    }
    ssize_t p=write(fd,  header, 20);
     if (p==-1)
    {
        perror("write");
        close(fd);
        return 1;
    }
     if (p == 0) 
    {
        fprintf(stderr, "写入未取得进展\n");
        close(fd);
        return 1;
    }   
    if (p!=(ssize_t)sizeof(header))
    {
         fprintf(stderr,
                "包头写入不完整：期望%zu字节，实际%zd字节\n",
                sizeof(header),p);
        close(fd);
        return 1;
    }
    if (fsync(fd) == -1) 
    {
        perror("fsync");
        close(fd);
    return 1;
    }
     if (close(fd) == -1) 
    {
        perror("close");
        return 1;
    }
     printf("包头写入完成，共%zu字节\n", sizeof(header));
    return 0;
}
