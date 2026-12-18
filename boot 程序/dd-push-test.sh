lab_dir=$(mktemp -d)
cd "$lab_dir" || exit 1

# 准备一个 3 MiB 的源文件
dd if=/dev/urandom of=source.bin bs=1M count=3 status=none

# 每轮复制 1 MiB，读和写都使用同一个 offset
for ((offset=0; offset<3; offset+=1)); do
    echo "正在复制第 $((offset + 1)) 块，偏移 ${offset} MiB"
    dd if=source.bin of=copy.bin bs=1M \
        skip="$offset" seek="$offset" count=1 \
        conv=notrunc status=none || break
done

cmp source.bin copy.bin && echo "复制正确"