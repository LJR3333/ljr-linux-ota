/*
 * open/read 入门实验。
 * 固定以只读方式打开 test.txt，用 16 字节缓冲区连续读取两次，观察：
 * fd 是进程内文件描述符；第二次 read 会从第一次结束后的文件偏移继续。
 * 编译：gcc -Wall -Wextra -g open.c -o open_demo
 */
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>

int main(void)
{	
	char buf[16];
    int fd =open("test.txt",O_RDONLY) /* 只读打开 test.txt */;
	ssize_t n=read(fd,buf,sizeof(buf)-1); /* 留 1 字节给结尾的 '\0'。 */
    if (fd==-1) {
        perror("open");
        return 1;
    }
	if(n==-1)

	{
	perror("read");
		return 1;
	}
    printf("fd = %d\n", fd);
	buf[n]='\0';
	printf("n = %ld\n", n);
    /* 关闭已打开的文件 */
	ssize_t n2 = read(fd, buf, sizeof(buf) - 1);
	printf("第二次n = %ld\n", n2);
	 close(fd);
    return 0;
}



