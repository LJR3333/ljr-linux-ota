# i.MX6ULL Linux A/B OTA 实验

在 100ASK i.MX6ULL 上练习从 Linux 文件读写到双系统试启动与回滚。主机生成 OTA1 升级包，安装器校验长度和 CRC32 后写入模拟槽，启动控制程序记录待试启动槽和剩余次数，健康检查负责确认启动结果。

## 在 Ubuntu 上试用

在仓库根目录运行以下命令。示例只操作本机临时文件，无需连接开发板。

```sh
cd 实验程序
make host
tmp=$(mktemp -d) || exit 1
printf 'hello OTA\n' > "$tmp/firmware.bin"
./build/host/make_package "$tmp/firmware.bin" "$tmp/update.ota"
./build/host/verify_package "$tmp/update.ota"
make test-health
```

校验成功时 verify_package 应返回 0。test-health 使用临时状态文件和模拟检查。交叉编译使用 `make target TARGET_CC=/完整路径/arm-linux-gnueabihf-gcc`。

## 文件导航

- [学习索引](实验程序/README_学习索引.md) 记录早期文件 I/O 练习和 OTA1 的 20 字节包头。索引中的三字节示例和 ARM_CC 参数已过时。
- [状态读写](实验程序/boot_state.c) 使用四字节 ASCII 状态。例子 `BA2\n` 表示 B 已确认、A 待试启动、剩余两次，末尾为一个换行符。`B-0\n` 表示没有待试启动槽。
- [健康检查](实验程序/health_check.c) 与 [启动脚本](实验程序/S99ota-health) 用于板端启动确认。
- [板端实验](boot%20程序/) 包含 ARM 上板练习 hello_arm.c 和 Ubuntu 工程中的 U-Boot 源码 ota_boot.cmd 与镜像 ota_boot.scr。镜像内脚本与 .cmd 逐字节一致。boot_slect.sh 仅保留为早期草稿。boot_slect.sh 使用 U-Boot 命令，不能用 Bash 执行。

## 实验边界

板端实验约定 A 为 mmcblk1p2，B 为 mmcblk1p1。状态文件 /ota-tries-test.txt 位于 p2，覆盖该分区可能丢失状态。目录中的 ADB 和 dd 写盘实验可能覆盖整个目标分区，使用前务必核对实际分区和当前根文件系统。

此前手动重启实验记录为 `BA2 → BA1 → BA0 → B-0`。该记录未验证看门狗自动恢复。普通文件模拟安装和真实分区写入是分开的实验，CRC32 仅检查数据损坏，尚未实现升级包签名验证。
