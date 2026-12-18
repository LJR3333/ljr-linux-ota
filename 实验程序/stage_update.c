/*
 * stage_update - OTA“暂存”阶段的总控程序。
 * 用法：./stage_update update.ota boot_state.txt slot_a.img slot_b.img
 *
 * 流程：读取状态 -> 选择非活动槽 -> 校验并写入升级包负载 ->
 *       将该槽记录为 pending。它不会直接修改 active。
 */
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "boot_state.h"
#include "ota_installer.h"

int main(int argc,char *argv[])
{
   if (argc != 5) 
   {
        fprintf(stderr,
                "用法：%s 升级包 活动槽状态文件 "
                "SlotA文件 SlotB文件\n",
                argv[0]);
        return 1;
    }
    char inactive_slot;
    struct boot_state state;
    if(boot_state_load(argv[2], &state)== -1)
    {
        fprintf(stderr, "错误：无法加载启动状态\n");
        return 1;
    }

    
    const char *slot_path;
    
    /* 上一次升级尚未确认时禁止覆盖另一个槽，避免失去回滚基线。 */
    if(state.pending!='-')
    {fprintf(stderr,
            "错误：Slot %c 尚未确认，不能开始新升级\n",
            state.pending);
            return 1;
    }
    else if(state.active=='A')
    {
        inactive_slot='B';
        slot_path=argv[4];
    }
    else if(state.active=='B')
    {
        inactive_slot='A';
        slot_path=argv[3];
    }
    else
    {
        fprintf(stderr, "错误：活动槽状态无效\n");
        return 1;
    }
    
    printf("选择非活动槽%c:%s\n",inactive_slot,slot_path);
    struct ota_metadata metadata;

    /* 只有完整写入并做写后 CRC 校验成功，才允许更新 pending。 */
    if (install_package_to_slot(argv[1],
                                slot_path,
                                &metadata) == -1)
        return 1;
    state.pending = inactive_slot;
    state.tries_left = 2; /* 允许两次试启动，第三次失败后回滚。 */
    printf("升级包已写入Slot %c\n", inactive_slot);
    printf("待启动版本：%" PRIu32 "\n",
           metadata.firmware_version);
    if(boot_state_store_atomic(argv[2], &state)==-1)
    {
        fprintf(stderr, "错误：无法存储启动状态\n");
        return 1;
    }
    return 0;
}
