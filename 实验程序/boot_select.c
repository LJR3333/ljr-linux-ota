/*
 * boot_select - 模拟 Bootloader 的槽位选择。
 * 用法：./boot_select boot_state.txt
 * 只打印本次应该启动的槽，不修改状态文件。
 */
#include <stdio.h>
#include "boot_control.h"


int main(int argc,char *argv[])
{
   if (argc != 2) 
   {
        fprintf(stderr,
                "用法：%s 选择启动文件\n",
                argv[0]);
        return 1;
    }
    char boot_slot;
    if (select_boot_slot(argv[1], &boot_slot) == -1)
    {
        return 1;
    }

    printf("本次选择启动 Slot %c\n", boot_slot);
    return 0;
}
