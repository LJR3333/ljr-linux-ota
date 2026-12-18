#ifndef BOOT_CONTROL_H
#define BOOT_CONTROL_H

/* pending 为 A/B 时优先选择 pending，否则选择已确认的 active。 */
int select_boot_slot(const char *state_path,
                     char *boot_slot);

/* 将“active=A,pending=B”一类试启动状态确认成“active=B,pending=-”。 */
int mark_boot_success(const char *state_path,
                      char running_slot);

 /*
 * pending槽启动失败时清除 pending，保留原 active，实现回滚。
 * 例如：AB -> A-。
 */
int mark_boot_failure(const char *state_path,
                      char failed_slot);                    
 #endif
