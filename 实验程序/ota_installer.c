/*
 * ota_installer.c - 将已经验证的 OTA负载安装到指定模拟槽位。
 *
 * 安全顺序：先验证包 -> 确认源/目标不是同一文件 -> 清空目标 ->
 * 写入负载 -> fsync -> 重新计算目标 CRC。只有全部成功才返回 0。
 * 当前依赖 ftruncate，面向普通文件模拟；写真实块分区时需单独适配。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <sys/stat.h>
#include "ota_package.h"
#include "data_copy.h"
#include "crc32.h"


int install_package_to_slot(const char *package_path,
    const char *slot_path,
    struct ota_metadata *metadata_out)
{
    if (package_path == NULL || slot_path == NULL || metadata_out == NULL) {
        fprintf(stderr, "install_package_to_slot: 参数为空\n");
        return -1;
    }
   
    int package_fd=open(package_path,O_RDONLY);
    if(package_fd==-1)
    {
        perror("open");
        return -1;
    }
    
    struct ota_metadata metadata;
    /* 校验失败时绝不能改动槽位内容。 */
   if(ota_verify_package( package_fd,&metadata)==-1)
    {
        close(package_fd);
        return -1;
    }
    /* ota_verify_package 会读到 EOF，安装前必须重新定位到负载起点。 */
    if(lseek(package_fd,OTA_HEADER_SIZE,SEEK_SET)==(off_t)-1)
    {
        perror("lseek payload");
        close(package_fd);
        return -1;
    }
    int slot_fd = open(slot_path, O_WRONLY | O_CREAT,0644);
    if(slot_fd==-1)
    {
        perror("open");
        close(package_fd);
        return -1;
    }
    struct stat package_info;
    struct stat slot_info;
    if(fstat(package_fd, &package_info)==-1)
    {
        close(slot_fd);
        close(package_fd);
        perror("fstat source");
        return -1;  
    }
    if(fstat(slot_fd, &slot_info)==-1)
    {
        close(slot_fd);
        close(package_fd);
        perror("fstat source");
        return -1;  
    }
     if(package_info.st_dev==slot_info.st_dev &&package_info.st_ino==slot_info.st_ino)
    {
        fprintf(stderr, "错误：源文件和目标文件是同一个文件\n");
        close(slot_fd);
        close(package_fd);
        return -1;
    }
    /* 先完成同文件检查，再清空目标，防止把升级包自身截断。 */
    if(ftruncate(slot_fd,0)==-1)
    {
        perror("ftruncate");//比较不同后再清除文件内容
        close(slot_fd);
        close(package_fd);
        return -1;
    }
    if(copy_data(package_fd,slot_fd)==-1)
    {   
        close(slot_fd);
        close(package_fd);
        return -1;
    }
    if(fsync(slot_fd)==-1)
    {
        perror("fsync slot");
        close(package_fd);
        close(slot_fd);
        return -1;
    }
    uint32_t slot_crc;
    /* 写后校验用于发现写入错误或目标内容不完整。 */
    if( crc32_file(slot_path, &slot_crc)==-1)
    {
        fprintf(stderr,"读取计算crc错误");
        close(package_fd);
        close(slot_fd);
        return -1;
    }
    if(slot_crc!=metadata.payload_crc)
    {
        fprintf(stderr,
            "错误：写入槽位后的CRC不匹配\n"
            "期望：%08" PRIx32 "\n"
            "实际：%08" PRIx32 "\n",
            metadata.payload_crc,
            slot_crc);

        close(package_fd);
        close(slot_fd);
        return -1;
    }
    printf("安装成功\n");
    printf("版本：%" PRIu32 "\n", metadata.firmware_version);
    printf("CRC32：%08" PRIx32 "\n",metadata.payload_crc);
    printf("长度：%" PRIu32 "字节\n",
       metadata.payload_size);
    close(package_fd);
    close(slot_fd);
    /* 只有安装和写后校验全部成功，才把元数据交给调用者。 */
    *metadata_out = metadata;
    return 0;

}
