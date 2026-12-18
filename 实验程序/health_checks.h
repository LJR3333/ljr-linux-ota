#ifndef HEALTH_CHECKS_H
#define HEALTH_CHECKS_H

/* 成功返回 0，失败返回 -1。状态文件固定在 p2。 */
int check_state_mount(char slot);
int check_rootfs(char slot);
int check_storage(void);
int check_service(const char *name);

#endif
