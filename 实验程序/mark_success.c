#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>


#include "boot_control.h"
#include "boot_state.h"

int main(int argc,char *argv[])
{
    if (argc != 3) 
    {
        fprintf(stderr,
                "用法：%s state_file running_slot\n",
                argv[0]);
        return 1;
    }
    if (argv[2][0] == '\0' || argv[2][1] != '\0') 
    {
    fprintf(stderr, "错误：槽位必须是A或B\n");
    return 1;
    }
  
    if(mark_boot_success(argv[1], argv[2][0])==-1)
    {
        fprintf(stderr, "标记启动成功\n");
        return 1;
    }




    printf("Slot %c 已确认启动成功\n", argv[2][0]);
    return 0;
}