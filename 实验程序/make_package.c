/*
 * make_package - 在开发主机/发布服务器上制作 OTA1 升级包。
 * 用法：./make_package firmware.bin update.ota
 * 输出格式为 20 字节大端包头 + 原始 firmware.bin 内容。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/stat.h>

#include "crc32.h"
#include "data_copy.h"

static void put_u32_be(unsigned char *buf,uint32_t value)
{
    /* 明确按网络字节序写入，保证 x86 主机与 ARM设备解释一致。 */
    buf[0] = (value >> 24) & 0xFF;
    buf[1] = (value >> 16) & 0xFF;
    buf[2] = (value >> 8)  & 0xFF;
    buf[3] = value & 0xFF;
}
int main(int argc,char *argv[])
{   struct stat src_info;
    struct stat dst_info;
    uint32_t crc;
    if(argc != 3)
    {
        fprintf(stderr,"用法：%s 固件文件 输出升级包\n",argv[0]);
        return 1;
    }
    
    
    int src_fd = open(argv[1], O_RDONLY);
    if (src_fd == -1) 
    {
        perror("open firmware");
        return 1;
    }
    if(fstat(src_fd, &src_info)==-1)
    {
        close(src_fd);
        perror("fstat source");
        return 1;  
    }
    if(src_info.st_size<0 || (uint64_t)src_info.st_size > UINT32_MAX)
    {
        fprintf(stderr, "固件文件过大\n");
        close(src_fd);
        return 1;
    }
     if(crc32_file( argv[1],  &crc)==-1)
    {   
        close(src_fd);
        return 1;
    }
    int dst_fd = open(argv[2],O_WRONLY | O_CREAT,0644);
    if (dst_fd == -1) 
    {
        perror("open firmware");
        close(src_fd);
        return 1;
    }
    if(fstat(dst_fd, &dst_info)==-1)
    {
        close(dst_fd);
        close(src_fd);
        perror("fstat source");
        return 1;  
    }
     if(src_info.st_dev==dst_info.st_dev && src_info.st_ino==dst_info.st_ino)
    {
        fprintf(stderr, "错误：源文件和目标文件是同一个文件\n");
        close(src_fd);
        close(dst_fd);
        return 1;
    }
    if(ftruncate(dst_fd,0)==-1)
    {
        perror("ftruncate");//比较不同后再清除文件内容
        close(src_fd);
        close(dst_fd);
        return 1;
    }
    
   
    
   
    unsigned char header[20] = {'O', 'T', 'A', '1'};

    put_u32_be(header + 4, 1);                    // 包格式版本（当前固定为1）
    put_u32_be(header + 8, 1);                    // 固件版本（当前示例固定为1）
    put_u32_be(header + 12, (uint32_t)src_info.st_size);
    put_u32_be(header + 16, crc);
    if(write_all(header,sizeof(header),dst_fd)==-1)
    {
        close(src_fd);
        close(dst_fd);
        return 1;
    }
    if (copy_data(src_fd, dst_fd) == -1) 
    {
        close(src_fd);
        close(dst_fd);
        return 1;
    }
    if (fsync(dst_fd) == -1) 
    {
        perror("fsync");
        close(dst_fd); 
        close(src_fd);
        return 1;
    }
    if (close(src_fd) == -1) 
    {
    perror("close firmware");
    close(dst_fd);
    return 1;
    }

    if (close(dst_fd) == -1) 
    {
    perror("close package");
    return 1;
    }

printf("升级包制作完成：包头20字节，固件%lld字节\n",
       (long long)src_info.st_size);


    return 0;
}
