#include <iostream>
#include <sys/types.h>
#include <signal.h>

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cerr << "Usage: " << argv[0] << " - signumber pid" << std::endl;
        return 1;
    }

    int number = std::stoi(argv[1] + 1); // 去掉-
    pid_t pid = std::stoi(argv[2]);
    int n = kill(pid, number);
    return 0;
}