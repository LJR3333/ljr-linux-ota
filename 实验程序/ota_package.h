#ifndef OTA_PACKAGE_H
#define OTA_PACKAGE_H

#include <stdint.h>

#define OTA_HEADER_SIZE 20u

/* OTA1 包头中四个大端 32 位字段的解析结果。 */
struct ota_metadata 
{
    uint32_t format_version;
    uint32_t firmware_version;
    uint32_t payload_size;
    uint32_t payload_crc;
};

/*
 * 从 fd 开头校验魔数、格式版本、总长度和负载 CRC。
 * 成功返回 0 并填写 metadata；读取完成后 fd 位于文件末尾。
 * 无论成功或失败，本函数都不关闭 fd，调用者负责 close()。
 */
int ota_verify_package(int fd,struct ota_metadata *metadata);
#endif
