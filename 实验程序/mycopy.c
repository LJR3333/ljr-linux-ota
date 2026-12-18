/*
 * mycopy - 带同文件检测、fsync 和长度复核的文件复制练习。
 * 用法：./mycopy 源文件 目标文件
 * 复制循环复用 data_copy 模块；文件描述符仍由 main 统一关闭。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include "data_copy.h"

int main (int argc,char *argv[])
{   
    struct stat src_info;
    struct stat dst_info;
    
 
    if (argc != 3) 
    {
    fprintf(stderr, "用法：%s 源文件 目标文件\n", argv[0]);
    return 1;
    }
    int src_fd=open(argv[1],O_RDONLY);
    if (src_fd==-1)
    {
        perror("open source");
        
        return 1;
    }
    if (fstat(src_fd, &src_info) == -1) 
    {
    perror("fstat source");
    close(src_fd);
    return 1;
    }
   
   int dst_fd=open(argv[2], O_WRONLY | O_CREAT ,0644);
   if (dst_fd==-1)
    {
        perror("open destination");
        close(src_fd);
        return 1;
    }
   if (fstat(dst_fd, &dst_info) == -1) 
    {
    perror("fstat source");
    close(src_fd);
    close(dst_fd);
    return 1;
    }
    
    /* 路径名不同也可能指向同一 inode，所以比较设备号+inode。 */
    if(src_info.st_dev==dst_info.st_dev && src_info.st_ino==dst_info.st_ino)
    {
        fprintf(stderr, "错误：源文件和目标文件是同一个文件\n");
        close(src_fd);
        close(dst_fd);
        return 1;
    }
    if(ftruncate(dst_fd,0)==-1)
    {
        perror("ftruncate");
        close(src_fd);
        close(dst_fd);
        return 1;
    }
   
   if(copy_data(src_fd, dst_fd) == -1)
   {
    close(src_fd);
    close(dst_fd);
    return 1;
   } 
   if (fsync(dst_fd) == -1) 
   {
    perror("fsync");
    close(src_fd);
    close(dst_fd);
    return 1;
   } 
   if(fstat(dst_fd,&dst_info)==-1)
   {
    perror("fstat destination after copy");
    close(src_fd);
    close(dst_fd);
    return 1;
   }
   if(dst_info.st_size != src_info.st_size)
   {
    fprintf(stderr,
            "错误：文件大小不一致，源文件=%lld，目标文件=%lld\n",
            (long long)src_info.st_size,
            (long long)dst_info.st_size);
    close(src_fd);
    close(dst_fd);
    return 1;

   }
   printf("复制完成，一共 %lld 字节\n", (long long)dst_info.st_size);
    
   

    
    close(src_fd);
    close(dst_fd);
    return 0;
}
