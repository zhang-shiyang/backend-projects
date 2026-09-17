// #include <iostream>
// #include <sys/time.h>
// #include <sys/resource.h>
// #include <unistd.h>
// #include <signal.h>

// void handler(int signo)
// {
//     std::cout << "signo: " << signo << std::endl;
//     exit(1);
// }

// int main()
// {
//     for (int i = 1; i < 31; i++)
//     {
//         signal(i, handler);
//     }

//     // 测试CPU时长限制
//     // struct rlimit r;
//     // r.rlim_max = RLIM_INFINITY;
//     // r.rlim_cur = 1;
//     // setrlimit(RLIMIT_CPU, &r);

//     // while (1)
//     //     ;

//     // 测试内存限制
//     struct rlimit r;
//     r.rlim_max = RLIM_INFINITY;
//     r.rlim_cur = 1024 * 1024 * 10; // 10M
//     setrlimit(RLIMIT_AS, &r);
//     int count = 0;

//     while (true)
//     {
//         int *p = new int[1024 * 1024];
//         count++;
//         std::cout << "size: " << count << std::endl;
//         sleep(1);
//     }

//     return 0;
// }

#include"compile_run.hpp"

using namespace ns_compile_and_run;

int main()
{
    std::string in_json; // 出参
    Json::Value in_value;

    in_value["code"] = R"(
    #include<iostream> 
    int main()
    {
        std::cout<<"你可以看见我了"<<std::endl;
        return 0;
    })";
    in_value["input"] = "";
    in_value["cpu_limit"] = 1;
    in_value["mem_limit"] = 1024 * 30;
    Json::FastWriter writer;
    in_json = writer.write(in_value);
    std::cout << in_json << std::endl;

    std::string out_json; // 出参
    CompileAndRun::Start(in_json, &out_json);

    std::cout << out_json << std::endl;
    return 0;
}