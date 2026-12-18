/*
 * ota_package.c - 解析并验证自定义 OTA1 升级包。
 *
 * 20 字节包头（所有整数均为大端序）：
 *   0..3   魔数 "OTA1"
 *   4..7   包格式版本
 *   8..11  固件版本
 *   12..15 负载字节数
 *   16..19 负载 CRC32
 * 包头之后紧跟原始固件负载。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>
#include <sys/stat.h>

#include "crc32.h"

#include "ota_package.h"


static uint32_t get_u32_be(const unsigned char *buf)
{
    /* 手工解码可避免 CPU 大小端差异和未对齐访问。 */
    return ((uint32_t)buf[0] << 24) |
           ((uint32_t)buf[1] << 16) |
           ((uint32_t)buf[2] << 8)  |
           (uint32_t)buf[3];
}

static int read_exact(int fd, void *buf, size_t count)
{
    /* read() 可能短读，所以循环直到拿满 count 或遇到 EOF/错误。 */
    unsigned char *data = buf;
    size_t total = 0;

    while (total < count) {
        ssize_t n = read(fd, data + total, count - total);

        if (n == -1) {
            perror("read header");
            return -1;
        }

        if (n == 0) {
            fprintf(stderr, "错误：升级包头不完整\n");
            return -1;
        }

        total += (size_t)n;
    }

    return 0;
}

int ota_verify_package(int fd,struct ota_metadata *metadata)
{   struct stat ipackage_info;
    unsigned char header[OTA_HEADER_SIZE];
    if (metadata == NULL) {
        fprintf(stderr, "错误：metadata 指针为空\n");
        return -1;
    }
    if (lseek(fd, 0, SEEK_SET) == (off_t)-1) 
    {
        perror("lseek package");
        return -1;
    }
    
    if(read_exact(fd,header,sizeof(header))==-1)
    {
        return -1;
    }
   if (memcmp(header, "OTA1", 4) != 0) 
   {
    fprintf(stderr, "错误：升级包魔数不正确\n");
    return -1;
    }
    
     metadata->format_version   = get_u32_be(header + 4);
     metadata->firmware_version = get_u32_be(header + 8);
     metadata->payload_size     = get_u32_be(header + 12);
     metadata->payload_crc     = get_u32_be(header + 16);
    if(metadata->format_version != 1)
    {
        fprintf(stderr,"错误：不支持包格式版本\n");
        return -1;
    }
    if(fstat(fd, &ipackage_info)==-1)
    {
        perror("fstat source");
        return -1;  
    }
    /* 同时拒绝截断包和尾部夹带额外字节的包。 */
    if ((uint64_t)ipackage_info.st_size !=
    20u + (uint64_t)metadata->payload_size) 
    {
        fprintf(stderr, "错误：升级包长度不匹配\n");
        return -1;
    }
    uint32_t actual_crc;
    /* 此时 fd 正好位于 20 字节包头之后，因此只计算负载 CRC。 */
    if(crc32_fd(fd,&actual_crc)==-1)
    {
        return -1;
    }
    if(actual_crc != metadata->payload_crc)
    {
        fprintf(stderr,"错误：固件CRC32不匹配\n"
            "包头记录：%08" PRIx32 "\n"
            "实际计算：%08" PRIx32 "\n",
            metadata->payload_crc, actual_crc);
            return -1;
            
    }
    return 0;
}

