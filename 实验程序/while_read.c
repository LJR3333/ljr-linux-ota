/*
 * while_read - 第一个支持任意长度和短写处理的文件复制程序。
 * 用法：./while_read_demo 源文件 目标文件
 * 外层循环 read 到 EOF；内层循环保证本轮读到的 n1 字节全部写完。
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
int main (int argc,char *argv[3])
{
    if (argc != 3) 
    {
    fprintf(stderr, "用法：%s 源文件 目标文件\n", argv[0]);
    return 1;
    }
   char buf[16];
   int dst_fd=open(argv[2], O_WRONLY | O_CREAT | O_TRUNC,0644);
  
    if (dst_fd==-1)
    {
        perror("open source");
        return 1;
    }
     int src_fd=open(argv[1],O_RDONLY);
      if (src_fd==-1)
    {
        perror("open destination");
        close(dst_fd);
        return 1;
    }
    while(1) /* 直到 read 返回 0（EOF）。 */
    {
     ssize_t n1 = read(src_fd, buf, sizeof(buf));
    if (n1==-1)
    {
         perror("read");
         close(src_fd);
         close(dst_fd);
        return 1;
    }
    if(n1==0)
    {
       break; 
    }
    ssize_t total = 0;
    while(total<n1) /* write 可能短写，因此不能假设一次写完。 */
    {
    ssize_t p1=write(dst_fd, buf+total, n1-total);
    
    if (p1==-1)
    {
         perror("write");
         close(src_fd);
         close(dst_fd);
         
        return 1;
    }
     if (p1 == 0) 
    {
        fprintf(stderr, "写入未取得进展\n");
        close(src_fd);
        close(dst_fd);
        return 1;
    }   
    
    
    total+=p1;
    }
    printf("读取n1=%ld\n",n1);
    printf("写入total=%ld\n",total);
    }   
     printf("fd=%d",dst_fd);
     printf("fd=%d",src_fd);
    
   

    
    close(src_fd);
    close(dst_fd);
    return 0;
}
