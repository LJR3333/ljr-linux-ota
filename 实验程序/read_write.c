/*
 * 两轮 read/write 复制练习。
 * 每轮最多 16 字节，因此本程序最多复制 32 字节，用于理解文件偏移会自动前进。
 * 它仍不是任意长度文件复制工具；下一阶段版本是 while_read.c。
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
    ssize_t n1 = read(src_fd, buf, sizeof(buf));
    if (n1==-1)
    {
         perror("read");
         close(src_fd);
         close(dst_fd);
        return 1;
    }
    else if(n1>0)
    {
        ssize_t p1=write(dst_fd, buf, n1);
    
    if (p1==-1)
    {
         perror("write");
         close(src_fd);
         close(dst_fd);
         
        return 1;
    }
        printf("写入p1=%ld\n",p1);
    } 
    ssize_t n2 = read(src_fd, buf, sizeof(buf));
    if (n2==-1)
    {
         perror("read");
         close(src_fd);
         close(dst_fd);
        return 1;
    }
    else if(n2>0)
    {
        ssize_t p2=write(dst_fd, buf, n2);
    
    if (p2==-1)
    {
         perror("write");
         close(src_fd);
         close(dst_fd);
         
        return 1;
    }
        printf("写入p2=%ld\n",p2);
    }   
    printf("fd=%d",dst_fd);
    printf("fd=%d",src_fd);
    printf("读取n1=%ld\n",n1);
    printf("读取n2=%ld\n",n2);

    
    close(src_fd);
    close(dst_fd);
    return 0;
}
