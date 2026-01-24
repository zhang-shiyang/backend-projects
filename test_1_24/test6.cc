#include<stdio.h>
#include<signal.h>
#include<unistd.h>

void handler(int sig)
{
    printf("catch a sig: %d\n", sig);
}

int main()
{
    //signal(SIGFPE, handler);
    sleep(1);
    int a = 10;
    a /= 0;
    while(1)
        ;
    return 0;
}