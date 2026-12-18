#ifndef CRC32_H
#define CRC32_H

#include <stdint.h>

/* 打开 path，计算整个文件的标准 CRC-32，并通过 out_crc 返回结果。 */
int crc32_file(const char *path, uint32_t *out_crc);

/*
 * 从 fd 的“当前位置”计算到 EOF，并把 fd 留在 EOF。
 * 这使 ota_verify_package 可以先读包头，再只校验后面的负载。
 * 本函数不会关闭 fd，调用者仍负责 close()。
 */
int crc32_fd(int fd, uint32_t *out_crc);

#endif
