#!/usr/bin/env bash
# 在 Ubuntu 的 output/images 目录用 bash 运行本文件。真正执行会覆盖板上 p1 的前 700 MiB。
# 单独保存成脚本后，原来为方便粘贴而写的 bash <<'OTA' 和末尾 OTA 不再需要。
# 传输路线：Ubuntu 的 rootfs.ext4 → Ubuntu 临时块 → 板上 /tmp 临时块 → 板上 eMMC p1。
set -eu             # 普通命令失败就退出；使用未定义变量时报错。
set -o pipefail     # 管道中任一命令失败，整个管道报告失败（Ubuntu 这一侧）。

serial=0123456789ABCDEF    # adb -s 只操作这块板。
expected=5d253fa776898b31a4d40b33202862925a7d7547f3d70b7a3577d1e43a33a9c5
image=rootfs.ext4          # 相对于运行时所在目录；这是源镜像。

# ① Ubuntu 检查源文件。$(...) 表示运行括号里的命令，用输出代替这段表达式。
# stat -L 跟随软链接；%s 返回字节数。700 MiB = 734003200 字节。
test "$(stat -Lc %s "$image")" = 734003200
printf '%s  %s\n' "$expected" "$image" | sha256sum -c -

# ② adb shell 引号内的命令在开发板执行。&& 表示上一步成功才继续。
# 核实当前系统从 p2 启动、p1 是 1000 MiB 块设备，且没有挂载或用作交换分区。
# 179:1 是这块板 p1 的主:次设备号。通过全部检查才让板子回传 READY。
# tr 删除旧版 adb 返回的回车，方便 Ubuntu 准确比较文字标记。
ready=$(adb -s "$serial" shell '
    grep -Eq "(^| )root=/dev/mmcblk1p2( |$)" /proc/cmdline &&
    test -b /dev/mmcblk1p1 &&
    test "$(cat /sys/class/block/mmcblk1p1/size)" = 2048000 &&
    ! grep -q " 179:1 " /proc/self/mountinfo &&
    ! grep -q "^/dev/mmcblk1p1 " /proc/swaps &&
    echo READY
' | tr -d '\r')
if [ "$ready" != READY ]; then
    echo "停止：板端目标检查未通过，尚未开始写入。" >&2
    exit 1
fi

# 两端各准备一个临时文件，后面的每轮都重复利用。trap 在脚本退出时清理 Ubuntu 的文件。
chunk=$(mktemp)
trap 'rm -f -- "$chunk"' EXIT
remote=$(adb -s "$serial" shell 'mktemp /tmp/ota-chunk.XXXXXX' | tr -d '\r')
[[ "$remote" =~ ^/tmp/ota-chunk\.[A-Za-z0-9]+$ ]]  # 检查返回的是预期临时路径。

# ③ 700 MiB 分成 28 块。offset 依次是 0、25、50……675，单位 MiB。
for ((offset=0; offset<700; offset+=25)); do
    echo "正在写第 $((offset / 25 + 1))/28 块，偏移 ${offset} MiB"

    # Ubuntu：if 是输入，of 是输出；bs 设为 1 MiB，因此 skip 和 count 都按 MiB 数。
    #if=    从哪里读        input file
    #of=    写到哪里        output file
    #skip=  输入端跳过几块，再读
    #seek=  输出端跳过几块，再写
    # 例如第二轮跳过源镜像的前 25 MiB，再读 25 MiB 到临时文件。
    dd if="$image" of="$chunk" bs=1048576 skip="$offset" count=25 status=none
    test "$(stat -c %s "$chunk")" = 26214400
    adb -s "$serial" push "$chunk" "$remote"

    # 板端：先核对收到 25 MiB，再写入 p1。seek 是输出端偏移，与源端的 skip 配对。
    # 第二轮从 p1 的 25 MiB 处写，因此第一轮的数据会保留。notrunc 表示不截断输出。
    # 外层双引号让 Ubuntu 填入 remote 和 offset；转义的美元符让 wc 在板上执行。
    #写法	在这里的意思
    #<<< "$result"	把变量里的文字交给 grep 搜索
    #grep -qx CHUNK_OK	-x 要求整行匹配，`-q` 表示只用成功或失败表示搜索结果
    #!	把条件取反，所以没找到才进入 then
    #>&2	把提示写到标准错误，类似 C 的 fprintf(stderr, ...)
    #exit 1	立即结束整个脚本并报告失败，比 break 更彻底；后面的“写完校验”也不会执行
    result=$(adb -s "$serial" shell "
        test \"\$(wc -c < '$remote')\" -eq 26214400 &&
        dd if='$remote' of=/dev/mmcblk1p1 bs=1048576 seek=$offset conv=notrunc &&
        echo CHUNK_OK
    " | tr -d '\r')
    # 旧版 adb：用板端返回的成功标记判断 dd 是否成功。<<< 把文本交给 grep。
    if ! grep -qx CHUNK_OK <<< "$result"; then
        printf '停止：本块未确认写入成功。\n%s\n' "$result" >&2
        exit 1
    fi
done

# ④ sync 等待写入刷盘，再移除板端临时块。只清理由 mktemp 创建的那个文件。
result=$(adb -s "$serial" shell "sync && rm -f '$remote' && echo SYNC_OK" | tr -d '\r')
grep -qx SYNC_OK <<< "$result"

# ⑤ 读回核验。这次 p1 出现在 if=，所以方向是读取。只算实际写入的前 700 MiB。
# 镜像若有任何字节在传输或写入中出错，读回的 SHA-256 就应与源哈希不同。
echo "28 块已写完，正在从 p1 读回校验……"
result=$(adb -s "$serial" shell \
    'dd if=/dev/mmcblk1p1 bs=1048576 count=700 | sha256sum' | tr -d '\r')
printf '%s\n' "$result"
if grep -Eq "^${expected}[[:space:]]" <<< "$result"; then
    echo "校验通过：B 槽前 700 MiB 与源镜像一致。"
else
    echo "校验未通过：保留 A 槽启动，不要试启动 B。" >&2
    exit 1
fi
