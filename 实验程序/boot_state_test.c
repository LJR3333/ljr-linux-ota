/*
 * boot_state_test - 手工测试 boot_state_load/store_atomic。
 * 默认读取当前目录 boot_state.txt；例如先执行：printf 'AB\n' > boot_state.txt
 * 上方被注释的代码用于测试写入，取消注释后会先原子保存 A/B 状态。
 */
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include "boot_state.h"
#include "data_copy.h"

int main(void)
{
    //struct boot_state state;
    //state.active = 'A';
    //state.pending = 'B';

    const char *path = "boot_state.txt";

    //if (boot_state_store_atomic(path, &state) == -1) 
    //{
        //fprintf(stderr, "保存启动状态失败\n");
       // return 1;
   // }

    struct boot_state loaded_state;
    if (boot_state_load(path, &loaded_state) == -1) 
    {
        fprintf(stderr, "加载启动状态失败\n");
        return 1;
    }

    printf("加载的启动状态: active=%c, pending=%c, tries_left=%d\n",
           loaded_state.active, loaded_state.pending, loaded_state.tries_left);

    return 0;
}
