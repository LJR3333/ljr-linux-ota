/*
 * 单次 read/write 复制练习（文件名含空格）。
 * 固定从 test.txt 最多读取 16 字节并写入 write.txt；超过 16 字节的内容不会复制。
 * 完整循环版本见 while_read.c，正式模块版本见 data_copy.c。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
int main ()
{
   char buf[16];
   int dst_fd=open("write.txt", O_WRONLY | O_CREAT | O_TRUNC,0644);
  
    if (dst_fd==-1)
    {
        perror("open source");
        return 1;
    }
     int src_fd=open("test.txt",O_RDONLY);
      if (src_fd==-1)
    {
        perror("open destination");
        close(dst_fd);
        return 1;
    }
    ssize_t n = read(src_fd, buf, sizeof(buf));
    if (n==-1)
    {
         perror("read");
         close(src_fd);
         close(dst_fd);
        return 1;
    }
    else if(n>0)
    {
        ssize_t p=write(dst_fd, buf, n);
    
    if (p==-1)
    {
         perror("write");
         close(src_fd);
         close(dst_fd);
        return 1;
        
    }
        printf("写入p=%ld\n",p);
    }   
    printf("fd=%d",dst_fd);
    printf("fd=%d",src_fd);
    printf("读取n=%ld\n",n);
    
    close(src_fd);
    close(dst_fd);
    return 0;
}
