#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <ctype.h>
#include "boot_state.h"
#include "health_checks.h"
#include "boot_control.h"

static int has_cmdline_arg(const char *buf,
                           const char *target)
{
    if (buf == NULL || target == NULL || *target == '\0')
    {
        return 0;
    }

    size_t len = strlen(target);
    const char *p = buf;

    while ((p = strstr(p, target)) != NULL)
    {
        int left_ok = (p == buf ||
                       isspace((unsigned char)p[-1]));

        int right_ok = (p[len] == '\0' ||
                        isspace((unsigned char)p[len]));

        if (left_ok && right_ok)
        {
            return 1;
        }

        p++;
    }

    return 0;
}
int get_running_slot(char *slot)
{
    if (slot == NULL) 
    {
        fprintf(stderr, "slot参数无效\n");
        return -1;
    }
    char buf[4096];
    int fd=open("/proc/cmdline",O_RDONLY);
    if(fd==-1)
    {
        perror("open");
        return -1;
    }
   

    size_t total = 0;
    while (total<sizeof(buf) - 1) 
    {
        ssize_t n = read(fd, buf+ total, sizeof(buf) - 1 - total);

        if (n == -1) 
        {
            perror("read");
            close(fd);
            return -1;
        }

        if (n == 0) 
        {
            break;
        }
       

        total += (size_t)n;
    }
    if (total == sizeof(buf) - 1)
        {
            char extra;
            ssize_t n = read(fd, &extra, 1);

            if (n == -1)
            {
                perror("read extra");
                close(fd);
                return -1;
            }

            if (n > 0)
            {
                fprintf(stderr, "启动参数过长，缓冲区发生截断\n");
                close(fd);
                return -1;
            }
        }
    buf[total] = '\0';  // 确保字符串以 null 结尾
    /* 拒绝多余的 root=，包括一条已知、一条未知的组合。 */
    int roots = 0;
    for (const char *p = buf; (p = strstr(p, "root=")) != NULL; p += 5)
        if (p == buf || isspace((unsigned char)p[-1]))
            roots++;
    if (roots != 1) {
        fprintf(stderr, "启动参数必须包含唯一的 root=\n");
        close(fd);
        return -1;
    }
    int has_p1 = has_cmdline_arg(buf, "root=/dev/mmcblk1p1");
    int has_p2 = has_cmdline_arg(buf, "root=/dev/mmcblk1p2");
    if (has_p1)
    {
        *slot = 'B';
    }
    else if(has_p2==1)
    {
        *slot = 'A';
    }
    else
    {
        fprintf(stderr, "未找到有效的 root 参数\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

static int check_trial_boot(char running_slot,
                            const struct boot_state *state)
{   
    if (state == NULL)
    {
        return -1;
    }
    if (running_slot != 'A' && running_slot != 'B') 
    {
        fprintf(stderr, "running_slot参数无效\n");
        return -1;
    }

    if (state->pending == '-')
    {
        if (state->active == running_slot)
        {
            return 0;
        }

        return -1;
    }

    if (state->pending == running_slot)
    {
        return 1;
    }

    return -1;
}

static int run_health_checks(char running_slot, const char *service)
{
    if (check_rootfs(running_slot) == -1) {
        fprintf(stderr, "根文件系统检查失败\n");
        return -1;
    }
    if (check_storage() == -1) {
        fprintf(stderr, "存储系统检查失败\n");
        return -1;
    }
    if (service && check_service(service) == -1) {
        fprintf(stderr, "进程检查失败：%s\n", service);
        return -1;
    }
    return 0;
}

/* 稳定启动不写状态；失败不扣次数，剩余次数由 U-Boot 管理。 */
static int process_boot(char running_slot, const char *path, const char *service)
{
    struct boot_state state;
    if (boot_state_load(path, &state) == -1)
        return 1;
    printf("运行槽位=%c，确认前状态=%c%c%u\n", running_slot,
           state.active, state.pending, (unsigned)state.tries_left);
    int result = check_trial_boot(running_slot, &state);
    if (result == -1) {
        fprintf(stderr, "启动状态不一致\n");
        return 1;
    }
    if (result == 0) {
        puts("稳定启动，无需重复确认");
        return 0;
    }

    /* AB0 仍能确认本次 B 启动。只有下一次进 U-Boot 才决定回滚。 */
    if (run_health_checks(running_slot, service) == -1) {
        fprintf(stderr, "健康检查失败，不确认升级\n");
        return 1;
    }
    if (mark_boot_success(path, running_slot) == -1) {
        fprintf(stderr, "健康检查通过，但保存确认状态失败\n");
        return 1;
    }
    if (boot_state_load(path, &state) == -1 || state.active != running_slot ||
        state.pending != '-' || state.tries_left != 0) {
        fprintf(stderr, "确认后状态回读异常，请核对文件\n");
        return 1;
    }
    printf("确认成功，当前状态=%c-0\n", state.active);
    return 0;
}

int main(int argc, char **argv)
{
    char running_slot;
    if (argc > 2 || (argc == 2 && (!argv[1][0] || strlen(argv[1]) > 15))) {
        fprintf(stderr, "用法：%s [关键进程名，最多15字节]\n", argv[0]);
        return 1;
    }
    if (get_running_slot(&running_slot) == -1 ||
        check_state_mount(running_slot) == -1)
        return 1;

    const char *path = running_slot == 'A' ? "/ota-tries-test.txt"
                                         : "/mnt/ota-state/ota-tries-test.txt";
    return process_boot(running_slot, path, argc == 2 ? argv[1] : NULL);
}
