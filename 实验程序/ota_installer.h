#ifndef OTA_INSTALLER_H
#define OTA_INSTALLER_H

#include "ota_package.h"

/*
 * 校验 package_path 后，把其中的负载写入 slot_path，并执行写后 CRC 校验。
 * 当前学习版的 slot_path 是普通文件；成功返回 0 并填写 metadata_out。
 */
int install_package_to_slot(
    const char *package_path,
    const char *slot_path,
    struct ota_metadata *metadata_out);

#endif
