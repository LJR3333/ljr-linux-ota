if size mmc 1:2 /ota-tries-test.txt; then
    if test "${filesize}" = "4"; then 
    #size 会把文件大小写入 filesize，
        if ext2load mmc 1:2 ${loadaddr} /ota-tries-test.txt; then
            md.b ${loadaddr} 4
        else
            echo "load ota-tries-test.txt failed"
            exit
        fi
    else
        echo "invalid file size"
        exit
    fi
else
    echo "file not found"
    exit
fi
setexpr addr_active ${loadaddr}
setexpr addr_pending ${loadaddr} + 1
setexpr addr_tries ${loadaddr} + 2
setexpr.b raw_active *${addr_active}
setexpr.b raw_pending *${addr_pending}
setexpr.b raw_tries *${addr_tries}
if test "${raw_tries}" = 30; then
    setenv demo_tries 0
elif test "${raw_tries}" = 31; then
    setenv demo_tries 1
elif test "${raw_tries}" = 32; then
    setenv demo_tries 2
else
    echo "invalid tries"
    exit
fi
printenv raw_active raw_pending raw_tries
if test "${raw_active}" = 41; then 
    setenv demo_active A 
elif test "${raw_active}" = 42; then 
    setenv demo_active B 
else
     
    echo "invalid active"
    exit 
fi
if test "${raw_pending}" = "41"; then
    setenv demo_pending A
elif test "${raw_pending}" = "42"; then
    setenv demo_pending B
elif test "${raw_pending}" = "2d"; then
    setenv demo_pending -
else
    
    echo "invalid pending"
    exit
fi
if test "${demo_active}" = "${demo_pending}"; then
    echo "active 与 pending 相同，停止启动"
    exit
fi
setenv demo_slot
if test "${demo_pending}" = "-"; then
    if test "${demo_tries}" = 0; then
         setenv demo_slot "${demo_active}"
    
    else
        echo "error slot"
        exit
    fi
   
elif test "${demo_tries}" -gt 0; then
    setexpr demo_tries ${demo_tries} - 1
    setexpr raw_tries ${demo_tries} + 30
    mw.b ${addr_tries} ${raw_tries} 1
    if ext4write mmc 1:2 ${loadaddr} /ota-tries-test.txt 4; then
         setenv demo_slot "${demo_pending}"
       
        
    else
        echo "save retry count failed"
        exit
    fi
else
    mw.b ${addr_pending} 2d 1
    if ext4write mmc 1:2 ${loadaddr} /ota-tries-test.txt 4; then
        setenv demo_pending -
        setenv demo_slot "${demo_active}"
    else
        echo "save rollback state failed"
        exit
    fi
fi
md.b ${loadaddr} 4

if test "${demo_slot}" = "B"; then
    setenv mmcpart 1
    setenv mmcroot '/dev/mmcblk1p1 rootwait rw'
    run mmcargs
    printenv mmcdev mmcpart bootargs

    if ext2load mmc ${mmcdev}:${mmcpart} ${loadaddr} /boot/zImage; then
        if ext2load mmc ${mmcdev}:${mmcpart} ${fdt_addr} /boot/100ask_imx6ull_mini.dtb; then
            bootz ${loadaddr} - ${fdt_addr}
        else
            echo "加载 B 槽设备树失败，停止启动"
            exit
        fi
    else
        echo "加载 B 槽内核失败，停止启动"
        exit
    fi

elif test "${demo_slot}" = "A"; then
    setenv mmcpart 2
    setenv mmcroot '/dev/mmcblk1p2 rootwait rw'
    run mmcargs
    printenv mmcdev mmcpart bootargs

    if ext2load mmc ${mmcdev}:${mmcpart} ${loadaddr} /boot/zImage; then
        if ext2load mmc ${mmcdev}:${mmcpart} ${fdt_addr} /boot/100ask_imx6ull_mini.dtb; then
            bootz ${loadaddr} - ${fdt_addr}
        else
            echo "加载 A 槽设备树失败，停止启动"
            exit
        fi
    else
        echo "加载 A 槽内核失败，停止启动"
        exit
    fi

else
    echo "错误：demo_slot 不是 A 或 B，停止启动"
    exit
fi