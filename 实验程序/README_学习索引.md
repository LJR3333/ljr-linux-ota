# Linux 文件 I/O 与 A/B OTA 学习索引

这个目录记录了从 `open/read/write` 到 A/B OTA 原型的逐步练习。正式 OTA 主线和早期 I/O 练习都保留，但构建产物统一放入 `build/`，不再与源码混在一起。

## 1. 文件 I/O 基础

| 文件 | 作用 | 典型用法/说明 |
|---|---|---|
| `open.c` | 打开文件并连续读取两次 | 观察 fd 与文件偏移 |
| `write.c` | 截断并写入 `hello` | 观察 `O_CREAT`、`O_TRUNC` |
| `read write.c` | 单次复制最多 16 字节 | 文件名含空格，早期实验 |
| `read_write.c` | 两次复制，最多 32 字节 | 理解连续 read 的偏移 |
| `while_read.c` | 任意长度复制并处理短写 | `./while_read_demo src dst` |
| `mycopy.c` | 同文件检测、`fsync`、长度复核 | 复用 `copy_data()` |

核心概念：

- `open()` 返回的是当前进程的文件描述符，不是文件地址。
- `read()` 返回实际读取字节数；`0` 表示 EOF，`-1` 表示失败。
- `write()` 可能短写，因此可靠代码必须循环到全部写完。
- `fsync()` 请求把文件数据同步到持久存储。
- `st_dev + st_ino` 可判断两个路径是否实际指向同一个文件。

## 2. 可复用基础模块

| 文件 | 作用 |
|---|---|
| `data_copy.c/.h` | `write_all()` 与 `copy_data()`可靠读写循环 |
| `crc32.c/.h` | 对路径或已有 fd 计算 CRC-32 |
| `crc32_tool.c` | 独立 CRC 命令行练习 | `./crc32_tool 文件` |

`crc32_fd()`从 fd 的当前位置算到 EOF。OTA校验先读取 20 字节包头，因此调用它时只会计算后面的负载。

## 3. OTA1 升级包

升级包布局：

```text
偏移  长度  含义
0     4     魔数 "OTA1"
4     4     包格式版本（大端）
8     4     固件版本（大端）
12    4     负载长度（大端）
16    4     负载 CRC32（大端）
20    N     原始固件负载
```

| 文件 | 作用 | 用法 |
|---|---|---|
| `make_header.c` | 早期实验：只生成20字节包头 | `./make_header firmware.bin header.bin` |
| `make_package.c` | 主机端生成完整升级包 | `./make_package firmware.bin update.ota` |
| `ota_package.c/.h` | 解析魔数、版本、长度并校验负载 CRC | 库接口 |
| `verify_package.c` | 只校验，不写槽 | `./verify_package update.ota` |
| `ota_installer.c/.h` | 校验后把负载写入模拟槽并做写后 CRC | 库接口 |
| `install_package.c` | 安装器命令行外壳 | `./install_package update.ota slot_b.img` |

真实工程中，`make_package`通常运行在开发电脑或 CI服务器；`verify_package`、`stage_update`等运行在目标设备。

## 4. A/B 启动状态机

当前统一状态文件固定为 3 字节，例如：

```text
A-\n   当前确认槽为 A，没有待启动升级
AB\n   当前确认槽为 A，下次试启动 B
B-\n   B 已启动并确认成功
```

正常升级状态链：

```text
A-  --stage_update-->  AB  --boot_select-->  启动B
AB  --mark_success B-->  B-
```

| 文件 | 作用 | 用法 |
|---|---|---|
| `boot_state.c/.h` | 读取并原子保存 `active+pending` | 库接口 |
| `boot_state_test.c` | 手工测试状态文件解析 | `./boot_state_test` |
| `boot_control.c/.h` | 选择启动槽、确认启动成功 | 库接口 |
| `boot_select.c` | 模拟 Bootloader选择 | `./boot_select boot_state.txt` |
| `mark_success.c` | 新系统健康检查成功后确认 | `./mark_success boot_state.txt B` |
| `stage_update.c` | 选择非活动槽、安装并设置 pending | 见下方完整流程 |

完整模拟流程：

```bash
printf 'A-\n' > boot_state.txt
printf 'old A\n' > slot_a.img
printf 'old B\n' > slot_b.img

./stage_update update.ota boot_state.txt slot_a.img slot_b.img
./boot_select boot_state.txt
./mark_success boot_state.txt B
```

`stage_update`参数顺序：

```text
argv[1] 升级包
argv[2] 统一启动状态文件
argv[3] Slot A 文件
argv[4] Slot B 文件
```

## 5. 已清理的旧状态实现

旧的 `slot_state`、`slot_select` 与拼错且未完成的 `solt_state.c` 已删除。当前只保留 `boot_state.c/.h` 这一套统一状态接口，避免两套状态格式并存。

## 6. 构建

Ubuntu/x86 主机工具：

```bash
make
# 等价于 make host
# 输出到 build/host/
```

i.MX6ULL ARM 板端程序：

```bash
export ARM_CC=/完整路径/arm-buildroot-linux-gnueabihf-gcc
make target
# 输出到 build/target/
```

同时构建两套以及清理：

```bash
make both
make clean
```

不要把源码“移动”到 `build/host` 或 `build/target`。源码仍放在当前目录，Makefile 只把不同架构的可执行文件输出到对应目录。

## 7. 当前边界与后续工作

- 辅助模块遵守“谁 `open`，谁 `close`”，不会擅自关闭调用者的 fd。
- `boot_state_store_atomic()`完成了临时文件 `fsync + rename`，但严格掉电持久化还应在 `rename`后 `fsync`父目录。
- `ota_installer.c`目前面向普通文件模拟槽位；直接写真实 eMMC块分区前，需要去掉/适配 `ftruncate`并设计分区大小检查。
- 当前 CRC32 用于发现传输或写入损坏，不具备防篡改能力；真实 OTA 还需要数字签名校验。

下一阶段应加入自动测试和 `bootcount/bootlimit` 回滚逻辑，再把状态切换对接到 U-Boot 环境变量。
