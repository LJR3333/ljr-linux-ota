/*
 * install_package - ota_installer 模块的命令行外壳。
 * 用法：./install_package update.ota slot_b.img
 * 第二个参数是目标槽文件，并不固定只能是 Slot B。
 */
#include <stdio.h>
#include "ota_installer.h"

int main(int argc,char *argv[])
{
      if(argc != 3)
    {
        fprintf(stderr,"用法：%s 升级包 目标槽文件\n",argv[0]);
        return 1;
    }
    struct ota_metadata metadata;
    if (install_package_to_slot(argv[1],
                            argv[2],
                            &metadata) == -1)
        return 1;

    return 0;
}
