bash <<'OTA'
set -eu
set -o pipefail

serial=0123456789ABCDEF
expected=5d253fa776898b31a4d40b33202862925a7d7547f3d70b7a3577d1e43a33a9c5
image=rootfs.ext4

# 1. 写入前检查源镜像和目标分区
test "$(stat -Lc %s "$image")" = 734003200
printf '%s  %s\n' "$expected" "$image" | sha256sum -c -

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

chunk=$(mktemp)
trap 'rm -f -- "$chunk"' EXIT
remote=$(adb -s "$serial" shell 'mktemp /tmp/ota-chunk.XXXXXX' | tr -d '\r')
[[ "$remote" =~ ^/tmp/ota-chunk\.[A-Za-z0-9]+$ ]]

# 2. 每次取 25 MiB，传到板上，再写入 p1 的对应偏移
for ((offset=0; offset<700; offset+=25)); do
    echo "正在写第 $((offset / 25 + 1))/28 块，偏移 ${offset} MiB"

    dd if="$image" of="$chunk" bs=1048576 skip="$offset" count=25 status=none
    test "$(stat -c %s "$chunk")" = 26214400
    adb -s "$serial" push "$chunk" "$remote"

    result=$(adb -s "$serial" shell "
        test \"\$(wc -c < '$remote')\" -eq 26214400 &&
        dd if='$remote' of=/dev/mmcblk1p1 bs=1048576 seek=$offset conv=notrunc &&
        echo CHUNK_OK
    " | tr -d '\r')

    if ! grep -qx CHUNK_OK <<< "$result"; then
        printf '停止：本块未确认写入成功。\n%s\n' "$result" >&2
        exit 1
    fi
done

# 3. 刷盘，再从 B 槽读回完整的 700 MiB 做校验
result=$(adb -s "$serial" shell "sync && rm -f '$remote' && echo SYNC_OK" | tr -d '\r')
grep -qx SYNC_OK <<< "$result"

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
OTA