# Linux OTA 学习项目 Makefile
#
# 常用命令：
#   make          只构建 Ubuntu/x86 主机工具
#   make target   构建 i.MX6ULL/ARM 板端程序
#   make deploy   检查 ADB、构建板端程序并上传
#   make both     同时构建主机和板端程序
#   make clean    删除 build 目录下的所有构建产物

# ?= 表示：如果命令行没有提供变量，就使用这里的默认值。
HOST_CC ?= gcc

# 将完整路径写在 Makefile 中，重启虚拟机后也不会消失。
# 如果工具链位置改变，也可以临时覆盖：
# make target TARGET_CC=/新的完整路径/arm-linux-gnueabihf-gcc
TARGET_CC ?= /home/book/100ask_imx6ull-sdk/ToolChain/gcc-linaro-6.2.1-2016.11-x86_64_arm-linux-gnueabihf/bin/arm-linux-gnueabihf-gcc

# -Wall/-Wextra/-Wpedantic：打开常用警告；-g：保留调试信息。
CFLAGS ?= -Wall -Wextra -Wpedantic -g

# ADB 命令和开发板上的部署目录。
ADB ?= adb
REMOTE_DIR ?= /root/ota-lab

# 源码不用移动；Make 只把不同架构的可执行文件放入不同目录。
HOST_DIR := build/host
TARGET_DIR := build/target

# 在 Ubuntu 主机运行的工具。
HOST_TARGETS := \
	$(HOST_DIR)/make_package \
	$(HOST_DIR)/verify_package \
	$(HOST_DIR)/boot_state_test

# 在 i.MX6ULL 开发板运行的程序。
TARGET_TARGETS := \
	$(TARGET_DIR)/verify_package \
	$(TARGET_DIR)/install_package \
	$(TARGET_DIR)/stage_update \
	$(TARGET_DIR)/boot_select \
	$(TARGET_DIR)/mark_success \
	$(TARGET_DIR)/mark_failure \
	$(TARGET_DIR)/health_check

# Make 默认执行文件中出现的第一个普通目标，因此 all 必须放在前面。
all: host

# 这两个目标没有自己的命令，而是通过依赖关系构建整组程序。
host: $(HOST_TARGETS)
target: check-target-cc $(TARGET_TARGETS)

# 同时构建两种架构。
both: host target

# $@ 表示当前目标名，例如 build/host。
$(HOST_DIR) $(TARGET_DIR):
	mkdir -p $@

# 竖线右边是“顺序依赖”：编译前保证目录存在，
# 但目录时间变化不会导致程序被重复编译。
$(HOST_DIR)/make_package: make_package.c crc32.c crc32.h data_copy.c data_copy.h | $(HOST_DIR)
	$(HOST_CC) $(CFLAGS) make_package.c crc32.c data_copy.c -o $@

$(HOST_DIR)/verify_package: verify_package.c ota_package.c ota_package.h crc32.c crc32.h | $(HOST_DIR)
	$(HOST_CC) $(CFLAGS) verify_package.c ota_package.c crc32.c -o $@

$(HOST_DIR)/boot_state_test: boot_state_test.c boot_state.c boot_state.h data_copy.c data_copy.h | $(HOST_DIR)
	$(HOST_CC) $(CFLAGS) boot_state_test.c boot_state.c data_copy.c -o $@

$(TARGET_DIR)/verify_package: verify_package.c ota_package.c ota_package.h crc32.c crc32.h | $(TARGET_DIR)
	$(TARGET_CC) $(CFLAGS) verify_package.c ota_package.c crc32.c -o $@

$(TARGET_DIR)/install_package: install_package.c ota_installer.c ota_installer.h ota_package.c ota_package.h crc32.c crc32.h data_copy.c data_copy.h | $(TARGET_DIR)
	$(TARGET_CC) $(CFLAGS) install_package.c ota_installer.c ota_package.c crc32.c data_copy.c -o $@

$(TARGET_DIR)/stage_update: stage_update.c boot_state.c boot_state.h ota_installer.c ota_installer.h ota_package.c ota_package.h crc32.c crc32.h data_copy.c data_copy.h | $(TARGET_DIR)
	$(TARGET_CC) $(CFLAGS) stage_update.c boot_state.c ota_installer.c ota_package.c crc32.c data_copy.c -o $@

$(TARGET_DIR)/boot_select: boot_select.c boot_control.c boot_control.h boot_state.c boot_state.h data_copy.c data_copy.h | $(TARGET_DIR)
	$(TARGET_CC) $(CFLAGS) boot_select.c boot_control.c boot_state.c data_copy.c -o $@

$(TARGET_DIR)/mark_success: mark_success.c boot_control.c boot_control.h boot_state.c boot_state.h data_copy.c data_copy.h | $(TARGET_DIR)
	$(TARGET_CC) $(CFLAGS) mark_success.c boot_control.c boot_state.c data_copy.c -o $@

$(TARGET_DIR)/mark_failure: mark_failure.c boot_control.c boot_control.h boot_state.c boot_state.h data_copy.c data_copy.h | $(TARGET_DIR)
	$(TARGET_CC) $(CFLAGS) mark_failure.c boot_control.c boot_state.c data_copy.c -o $@

HEALTH_COMMON := boot_control.c boot_state.c data_copy.c
HEALTH_HEADERS := health_checks.h boot_control.h boot_state.h data_copy.h
HEALTH_SRC := health_check.c health_checks.c $(HEALTH_COMMON)

$(TARGET_DIR)/health_check: $(HEALTH_SRC) $(HEALTH_HEADERS) | $(TARGET_DIR)
	$(TARGET_CC) $(CFLAGS) $(HEALTH_SRC) -o $@

$(HOST_DIR)/health_check: $(HEALTH_SRC) $(HEALTH_HEADERS) | $(HOST_DIR)
	$(HOST_CC) $(CFLAGS) $(HEALTH_SRC) -o $@

# 使用临时状态文件和模拟检查，不读写开发板的真实状态。
$(HOST_DIR)/health_test: health_test.c health_check.c $(HEALTH_COMMON) $(HEALTH_HEADERS) | $(HOST_DIR)
	$(HOST_CC) $(CFLAGS) health_test.c $(HEALTH_COMMON) -o $@

.PHONY: test-health
test-health: $(HOST_DIR)/health_check $(HOST_DIR)/health_test
	./$(HOST_DIR)/health_test

# 编译前检查交叉编译器，错误时给出容易理解的提示。
check-target-cc:
	@command -v "$(TARGET_CC)" >/dev/null 2>&1 || { \
		echo "错误：找不到 ARM 交叉编译器：$(TARGET_CC)"; \
		echo "请检查 Makefile 中的 TARGET_CC 路径"; \
		exit 1; \
	}

# 部署前同时检查 adb 命令和开发板连接状态。
check-adb:
	@command -v "$(ADB)" >/dev/null 2>&1 || { \
		echo "错误：Ubuntu 中找不到 adb 命令"; \
		exit 1; \
	}
	@$(ADB) get-state 2>/dev/null | grep -qx "device" || { \
		echo "错误：ADB 设备未连接，请先执行 adb devices"; \
		exit 1; \
	}
	@echo "ADB 设备连接正常"

# make deploy 的顺序：检查 ADB -> 构建 ARM 程序 -> 上传 -> 添加执行权限。
deploy: check-adb target
	$(ADB) shell "mkdir -p $(REMOTE_DIR)"
	$(ADB) push $(TARGET_DIR)/. $(REMOTE_DIR)/
	$(ADB) shell "chmod +x $(REMOTE_DIR)/*"
	@echo "部署完成：$(REMOTE_DIR)"

# 删除两种架构的全部构建产物，不删除源码。
clean:
	rm -rf build

# 这些名称表示操作，而不是磁盘上的同名文件。
.PHONY: all host target both check-target-cc check-adb deploy clean
