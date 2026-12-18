/*
 * verify_package - 只校验升级包，不写入任何槽位。
 * 用法：./verify_package update.ota
 * 成功时打印固件版本、负载长度和包头记录的 CRC32。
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

int main(int argc,char *argv[])
{   
    struct ota_metadata  metadata;
     if(argc != 2)
    {
        fprintf(stderr,"用法：%s 升级包文件\n",argv[0]);
        return 1;
    }
    
    int fd=open(argv[1],O_RDONLY);
    if(fd==-1)
    {
        perror("open");
        return 1;
    }
    
   if(ota_verify_package( fd,&metadata)==-1)
   {
    close(fd);
    return 1;
   }
    printf("升级包校验成功\n");
    printf("固件版本：%" PRIu32 "\n", metadata.firmware_version);
    printf("固件长度：%" PRIu32 "字节\n", metadata.payload_size);
    printf("CRC32：%08" PRIx32 "\n", metadata.payload_crc);
    close(fd);
    return 0;
}
