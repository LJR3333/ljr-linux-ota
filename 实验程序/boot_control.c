/*
 * boot_control.c - A/B 启动决策与成功确认。
 *
 * 这里只操作状态机，不负责写固件：
 *   A- -> 选择 A
 *   AB -> 选择 B
 *   AB + 确认 B 成功 -> B-
 */
#include <stdio.h>
#include "boot_control.h"
#include "boot_state.h"

int select_boot_slot(const char *state_path,
                     char *boot_slot)
{   
    if (boot_slot == NULL) 
    {
        fprintf(stderr, "boot_slot参数无效\n");
        return -1;
    }
    struct boot_state slot;
    if(boot_state_load(state_path, &slot)==-1)
    {
        fprintf(stderr,"读取slot_state错误");
        return -1;
    }
    /* 有 pending 就试启动新槽；没有 pending 才启动已确认槽。 */
    if(slot.pending=='-')
    {
        *boot_slot=slot.active;
    }
    else if(slot.tries_left>0)
    {
        *boot_slot=slot.pending;
        slot.tries_left--;
        if(boot_state_store_atomic(state_path, &slot)==-1)
        {
            fprintf(stderr,"写入状态文件错误");
            return -1;
        }
    }
    else
    {   
        
        slot.pending='-';
        if(boot_state_store_atomic(state_path, &slot)==-1)
        {
            fprintf(stderr,"写入状态文件错误");
            return -1;
        }
        *boot_slot=slot.active;
        fprintf(stderr,"pending槽尝试次数已用完，无法选择启动\n");
        return -1;
    }
    
    return 0;

}

int mark_boot_success(const char *state_path,
                      char running_slot)
{
    if(running_slot!='A'&&running_slot!='B')
    {
        fprintf(stderr, "running_slot参数无效\n");
        return -1;
    }
   
    char pending_slot;
    struct boot_state state;
    if( boot_state_load(state_path, &state)==-1)
    {
        fprintf(stderr,"读取pending_slot错误");
        return -1;
    }
    pending_slot = state.pending;
    if(pending_slot!='A'&&pending_slot!='B')
    {   
        fprintf(stderr,"pending_slot不为A也不为B");
        return -1;

    }
    /* 只能确认本次真正试启动的 pending 槽，不能确认旧 active。 */
    if(pending_slot!=running_slot)
    {
        fprintf(stderr,"running_slot非pending_slot");
        return -1;
    }
    /* 一次原子保存同时完成 active 切换和 pending 清除。 */
    state.active = running_slot;
    state.pending = '-';
    state.tries_left = 0;

    if (boot_state_store_atomic(state_path, &state) == -1)
    {    
        fprintf(stderr,"写入状态文件错误");
        return -1;
    }

    return 0;
    
}

int mark_boot_failure(const char *state_path,
                      char failed_slot)
{
    struct boot_state state;
    if(failed_slot!='A'&&failed_slot!='B')
    {
        fprintf(stderr, "failed_slot参数无效\n");
        return -1;
    }
    if(boot_state_load(state_path, &state)==-1)
    {
        fprintf(stderr,"读取slot_state错误");
        return -1;
    }
    if(state.pending=='-')
    {
        fprintf(stderr,"pending_slot为空");
        return -1;
    }   
    if(state.pending!=failed_slot)
    {
        fprintf(stderr,"failed_slot非pending_slot");
        return -1;
    }
    
    state.pending='-';
    state.tries_left=0;
    if(boot_state_store_atomic(state_path, &state)==-1)
    {
        fprintf(stderr,"写入状态文件错误");
        return -1;
    }
    return 0;
    
    
}