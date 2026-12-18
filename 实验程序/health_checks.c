#define _GNU_SOURCE
#include "health_checks.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

/* 比较实际挂载设备和块设备号。/dev/root 这个名字不能区分 p1 和 p2。 */
static int on_partition(const char *path, const char *device)
{
    struct stat mounted, block;
    if (lstat(path, &mounted) || stat(device, &block)) {
        perror("stat mount/device");
        return -1;
    }
    if (!S_ISDIR(mounted.st_mode) || !S_ISBLK(block.st_mode) ||
        mounted.st_dev != block.st_rdev) {
        fprintf(stderr, "%s 未挂载预期分区 %s\n", path, device);
        return -1;
    }
    return 0;
}

int check_state_mount(char slot)
{
    if (slot != 'A' && slot != 'B')
        return -1;
    /* B 槽未挂载 p2 时，禁止把普通目录中的旧文件当作真实状态。 */
    return on_partition(slot == 'A' ? "/" : "/mnt/ota-state", "/dev/mmcblk1p2");
}

int check_rootfs(char slot)
{
    struct statvfs fs;
    if (slot != 'A' && slot != 'B')
        return -1;
    const char *device = slot == 'A' ? "/dev/mmcblk1p2" : "/dev/mmcblk1p1";
    if (on_partition("/", device))
        return -1;
    if (statvfs("/", &fs)) {
        perror("statvfs /");
        return -1;
    }
    if (fs.f_flag & ST_RDONLY) {
        fprintf(stderr, "根分区为只读\n");
        return -1;
    }
    return 0;
}

int check_storage(void)
{
    /* 板上 /tmp 是内存盘，直接在当前根分区测试。先取消目录项，
       文件描述符仍可读写，进程退出后内核自动释放临时文件。 */
    char path[] = "/.ota-check-XXXXXX";
    const char data[] = "ota";
    char buf[sizeof(data)];
    int fd = mkstemp(path);
    if (fd < 0) {
        perror("mkstemp");
        return -1;
    }
    int result = -1;
    if (unlink(path) < 0) {
        perror("unlink probe");
    } else if (write(fd, data, sizeof(data)) != (ssize_t)sizeof(data) ||
               fsync(fd) < 0 || lseek(fd, 0, SEEK_SET) < 0 ||
               read(fd, buf, sizeof(buf)) != (ssize_t)sizeof(buf) ||
               memcmp(data, buf, sizeof(data)) != 0) {
        fprintf(stderr, "根分区写入、同步或读回失败\n");
    } else {
        result = 0;
    }
    if (close(fd) < 0) {
        perror("close probe");
        return -1;
    }
    return result;
}

/* 可选的进程存活检查。按 Linux comm 精确匹配，跳过僵尸进程。
   进程存在不能证明业务响应正常，后续可替换为应用心跳。 */
int check_service(const char *name)
{
    if (!name || !*name || strlen(name) > 15)
        return -1;
    DIR *dir = opendir("/proc");
    if (!dir) {
        perror("opendir /proc");
        return -1;
    }
    int result = -1;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        const char *pid = entry->d_name;
        if (!*pid || strspn(pid, "0123456789") != strlen(pid))
            continue;
        char path[300], line[512];
        snprintf(path, sizeof(path), "/proc/%s/stat", pid);
        FILE *fp = fopen(path, "r");
        if (!fp)
            continue;
        if (fgets(line, sizeof(line), fp)) {
            char *start = strchr(line, '(');
            char *end = strrchr(line, ')');
            if (start && end && end > start && end[1] == ' ' &&
                end[2] && end[2] != 'Z' && end[2] != 'X') {
                *end = '\0';
                if (!strcmp(start + 1, name))
                    result = 0;
            }
        }
        fclose(fp);
        if (result == 0)
            break;
    }
    closedir(dir);
    return result;
}
