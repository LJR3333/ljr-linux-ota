#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("Hello from i.MX6ULL!\n");
    printf("PID = %ld\n", (long)getpid());

    return 0;
}

