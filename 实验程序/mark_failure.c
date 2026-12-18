
#include <stdio.h>

#include "boot_control.h"

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr,
                "用法：%s state_file failed_slot\n",
                argv[0]);
        return 1;
    }
    if (argv[2][0] == '\0' || argv[2][1] != '\0') {
        fprintf(stderr, "错误：槽位必须是A或B\n");
        return 1;
    }
    if(mark_boot_failure(argv[1], argv[2][0])==-1)
    {
        fprintf(stderr, "标记启动失败失败\n");
        return 1;
    }

    printf("Slot %c 启动失败，已回滚\n", argv[2][0]);
    return 0;
}