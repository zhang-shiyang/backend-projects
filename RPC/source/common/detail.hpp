/*
    实现项目中用到的一些功能代码
    * 日志宏的定义
    * json的序列化和反序列化
    * uuid的生成
*/
#include<iostream>
#include<cstdio>
#include<ctime>
#include<iostream>
#include<string>
#include<memory>
#include<random>
#include<sstream>
#include<atomic>
#include<iomanip>
#include<jsoncpp/json/json.h>

namespace rpc
{
    #define LDBG 0
    #define LINF 1
    #define LERR 2
}