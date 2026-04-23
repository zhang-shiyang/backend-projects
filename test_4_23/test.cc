// #include <iostream>
// #include <signal.h>
// #include <sys/types.h>
// #include <unistd.h>

// // 打印未决表
// void PrintPending(sigset_t &pending) 
// {
//     printf("我是一个进程(%d), pending: ", getpid());
//     for (int signo = 31; signo >= 1; signo--) // 遍历1-31信号
//     {
//         if (sigismember(&pending, signo)) 
//         {
//             std::cout << "1"; 
//         }
//         else
//         {
//             std::cout << "0"; 
//         }
//     }
//     std::cout << std::endl;
// }

// void handler(int sig) // 2
// {
//     std::cout << "——————————————————————————————————————————————————————————————" << std::endl;
//     std::cout << "递达" << sig << "信号!" << std::endl; 
//     sigset_t pending; // 出参                           
//     int m = sigpending(&pending);                     
//     PrintPending(pending);
//     std::cout << "——————————————————————————————————————————————————————————————" << std::endl;
// }

// int main()
// {
//     signal(2, handler); // Ctrl+C  

//     sigset_t block, oblock; // 出参
//     sigemptyset(&block);
//     sigemptyset(&oblock);
//     for (int i = 1; i < 32; i++) // 1-31信号加入阻塞信号集
//         sigaddset(&block, i);  

//     // 覆盖设置进程的信号屏蔽字，并保存旧的屏蔽字到 oblock
//     int n = sigprocmask(SIG_SETMASK, &block, &oblock); 
//     std::cout << "阻塞1-31号信号!" << std::endl;

//     int cnt = 0;
//     while (true)
//     {
//         sigset_t pending; // 出参
//         int m = sigpending(&pending);
//         PrintPending(pending); // 打印当前未决信号集
//         if (cnt == 10)
//         {
//             std::cout << "已经过了10秒, 解除对1-31号信号的阻塞!" << std::endl;
//             sigprocmask(SIG_SETMASK, &oblock, nullptr); //  恢复原始屏蔽字
//         }
//         sleep(1);
//         cnt++;
//     }

//     return 0;
// }



#include<stdio.h>
#include<signal.h>

int flag = 0;

void handler(int sig)
{
	printf("change flag 0 to 1\n");
	flag = 1;
}

int main()
{
	signal(2, handler); 
	while(!flag);
	printf("process quit normal\n");
	
	return 0;
}