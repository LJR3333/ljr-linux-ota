/*
 * crc32_tool - 早期 CRC命令行练习，目标用法：./crc32_tool 文件。
 * 直接调用 crc32_file()；文件的打开与关闭由该函数负责。
 */
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "crc32.h"


int main( int argc,char *argv[])
{
   
   if (argc != 2) 
    {
    fprintf(stderr, "用法：%s 文件\n", argv[0]);
    return 1;
    }
    uint32_t crc;
    if(crc32_file(argv[1], &crc)==-1)
    {
        return 1;
    }
    printf("CRC32 = %08" PRIx32 "\n", crc);
    return 0;
    
}
