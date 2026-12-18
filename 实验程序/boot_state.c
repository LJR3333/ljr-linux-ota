/*
 * boot_state.c - 统一保存 A/B 启动状态。
 *
 * 文件格式固定为 3 字节：active、pending、'\n'。
 * 例如 A-\n 表示 A 已确认且无待升级；AB\n 表示当前 A、下次试启动 B。
 * boot_state_store_atomic() 先写同目录临时文件，再 rename 覆盖正式文件。
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "boot_state.h"
#include "data_copy.h"

static int read_exact(const char *path, char *slot)
{
    /* 状态文件必须“恰好”是 3 字节，少/多一个字节都视为损坏。 */
    int fd=open(path,O_RDONLY);
    if(fd==-1)
    {
        perror("open");
        return -1;
    }
    
    
   
   
    size_t total = 0;

    while (total < 4) 
    {
        ssize_t n = read(fd, slot + total, 4 - total);

        if (n == -1) 
        {
            perror("read");
            close(fd);
            return -1;
        }

        if (n == 0) 
        {
            fprintf(stderr, "状态文件不足4字节\n");
            close(fd);
            return -1;
        }

        total += (size_t)n;
    }

    char extra;
    ssize_t n = read(fd, &extra, 1);

    if (n == -1) 
    {
        perror("read extra");
        close(fd);
        return -1;
    }

    if (n != 0) 
    {
        fprintf(stderr, "状态文件超过4字节\n");
        close(fd);
        return -1;
    }

    
   
    if(slot[0]!='A'&&slot[0]!='B')
    {
        fprintf(stderr,"active_slot不为A也不为B\n");
        close(fd);
        return -1;
    }
     else if(slot[1]!='A'&&slot[1]!='B'&&slot[1]!='-')
    {
        fprintf(stderr,"pending_slot不为A也不为B也不为-\n");
        close(fd);
        return -1;
    }
    else if(slot[2]!='2'&&slot[2]!='1'&&slot[2]!='0')
    {
        fprintf(stderr,"第三字节不为正确的尝试次数\n");
        close(fd);
        return -1;
    }
    else if(slot[3]!='\n')
    {
        fprintf(stderr,"第四字节不为换行符\n");
        close(fd);
        return -1;
    }
    else if(slot[1]=='A'||slot[1]=='B')
    {
        if(slot[1]==slot[0])
        {
            fprintf(stderr,"active和pending不能相同\n");
            close(fd);
            return -1;
        }
    }
    else if(slot[1]=='-')
    {
        if(slot[2]!='0')
        {
            fprintf(stderr,"pending为-时，尝试次数必须为0\n");
            close(fd);
            return -1;
        }
    }
    
        
   
    
       
    close(fd);
    return 0;
}
int boot_state_load(const char *path, struct boot_state *state)
{
    /* 对外只暴露解析后的 active/pending，不让调用者处理原始字节。 */
    if(state==NULL)
    {   
        fprintf(stderr,"state指针为空\n");
        return -1;
    }
    char boot_slot[4];
    if(read_exact(path,boot_slot)==-1)
    {
        fprintf(stderr,"读取状态slot错误\n");
        return -1;
    }
    state->active=boot_slot[0];
    state->pending=boot_slot[1];
    state->tries_left=boot_slot[2]-'0';
    return 0;
}

int boot_state_store_atomic(const char *path,
                            const struct boot_state *state)
{
    if (path == NULL || state == NULL) 
    {
    fprintf(stderr, "错误：参数为空\n");
    return -1;
    }
    char tmp_path[512];

    int len = snprintf(tmp_path, sizeof(tmp_path),
                   "%s.tmp", path);

    if (len < 0 || (size_t)len >= sizeof(tmp_path)) 
    {
    fprintf(stderr, "错误：状态文件路径过长\n");
    return -1;
    }
    if (state->active != 'A' && state->active != 'B') 
    {
    fprintf(stderr, "错误：active必须是A或B\n");
    return -1;
    }

    if (state->pending != 'A' &&
    state->pending != 'B' &&
    state->pending != '-') 
    {
    fprintf(stderr, "错误：pending必须是A、B或-\n");
    return -1;
    }

    if (state->pending != '-' &&
    state->active == state->pending)    
    {
    fprintf(stderr, "错误：active和pending不能相同\n");
    return -1;
    }
    char boot_slot[4];
    boot_slot[0]=state->active;
    boot_slot[1]=state->pending;
    boot_slot[2]='0'+state->tries_left;
    boot_slot[3]='\n';

    /* 临时文件必须与正式文件在同一目录，rename 才能原子替换。 */
    int fd=open(tmp_path,O_WRONLY|O_CREAT|O_TRUNC,0644);
    if(fd==-1)
    {
        perror("open");
        unlink(tmp_path);
        return -1;
    }
    if(write_all(boot_slot, 4, fd)==-1)
    {
        perror("write_all");
        close(fd);
        unlink(tmp_path);
        return -1;
    }
    if(fsync(fd)==-1)
    {
        perror("fsync");
        close(fd);
        unlink(tmp_path);
        return -1;
    }
    if(close(fd)==-1)
    {
        perror("close");
        unlink(tmp_path);
        return -1;
    }
    /* rename 成功后，读取者只会看到完整旧状态或完整新状态。 */
    if(rename(tmp_path,path)==-1)
    {
        perror("rename");
        unlink(tmp_path);
        return -1;

    }
    /*
     * 当前学习版尚未 fsync 父目录；严格的掉电持久化还应在 rename 后
     * 打开父目录并 fsync(dir_fd)。
     */
    return 0;
}
