#ifndef BOOT_STATE_H
#define BOOT_STATE_H
#include <stdint.h>
/*
 * A/B 启动状态的内存表示。
 * 状态文件固定为 3 字节：active、pending、换行，例如 "AB\n" 或 "B-\n"。
 */

struct boot_state {
    char active;   /* 当前已经确认可用的槽位，只能是 'A' 或 'B'。 */
    char pending;  /* 下次试启动的槽位；'-' 表示没有待确认升级。 */
    uint8_t tries_left; /*pending 槽剩余的试启动次数，每次试启动前扣 1，0 表示不再尝试。 */
};

/* 从 path 读取并校验状态；成功返回 0，失败返回 -1。 */
int boot_state_load(const char *path, struct boot_state *state);

/*
 * 以“临时文件 -> fsync -> rename”的方式替换状态文件，避免读到半份内容。
 * 成功返回 0，失败返回 -1；不会修改 state 指向的结构体。
 */
int boot_state_store_atomic(const char *path,
                            const struct boot_state *state);

#endif
