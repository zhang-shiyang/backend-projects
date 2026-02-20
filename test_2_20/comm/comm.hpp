#pragma once

#include <iostream>
#include <cstdio>
#include <string>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#define PATH "."
#define FILENAME "fifo"

// 错误处理宏
#define ERR_EXIT(m)         \
    do                      \
    {                       \
        perror(m);          \
        exit(EXIT_FAILURE); \
    } while (0)

// 命名管道生命周期管理类
class NameFifo
{
public:
    NameFifo(const std::string &path, const std::string &name)
        : _path(path), _name(name)
    {
        _fifoname = _path + "/" + _name;
        umask(0);
        // 创建命名管道
        int n = mkfifo(_fifoname.c_str(), 0666);
        if (n < 0)
        {
            ERR_EXIT("mkfifo");
        }
        else
        {
            std::cout << "mkfifo " << _fifoname << " success" << std::endl;
        }
    }

    ~NameFifo()
    {
        // 删除命名管道文件
        int n = unlink(_fifoname.c_str());
        if (n == -1)
        {
            ERR_EXIT("unlink");
        }
        else
        {
            std::cout << "unlink " << _fifoname << " success" << std::endl;
        }
    }

private:
    std::string _path;     // 管道文件路径
    std::string _name;     // 管道文件名
    std::string _fifoname; // 管道文件完整路径
};

// 命名管道操作类
class FileOper
{
public:
    FileOper(const std::string &path, const std::string &name)
        : _path(path), _name(name), _fd(-1)
    {
        _fifoname = _path + "/" + _name;
    }

    ~FileOper()
    {
        Close();
    }

    // 以只读方式打开命名管道
    void OpenForRead()
    {
        _fd = open(_fifoname.c_str(), O_RDONLY);
        if (_fd < 0)
        {
            ERR_EXIT("open");
        }
        std::cout << "open fifo success" << std::endl;
    }

    // 以只写方式打开命名管道
    void OpenForWrite()
    {
        _fd = open(_fifoname.c_str(),O_WRONLY);
        if(_fd<0)
        {
            ERR_EXIT("open");
        }
        std::cout << "open fifo success" << std::endl;
    }

    // 向管道写入数据
    void Write()
    {
        std::string message;
        int cnt = 1;
        pid_t id = getpid();

        while(true)
        {
            std::cout << "Please Enter: ";
            std::getline(std::cin, message); // 读取整行输入（包含空格）
            message += ("[message number: " + std::to_string(cnt++) + ", process id: " + std::to_string(id) + "]");
            write(_fd,message.c_str(), message.size());
        }
    }

    // 从管道读取数据
    void Read()
    {
        while(true)
        {
            char buf[1024];
            int n = read(_fd, buf, sizeof(buf) - 1);
            if(n==-1)
            {
                std::cerr << "read failed" << std::endl;
                break;
            }
            else if(n==0)
            {
                std::cout << "Client Quit! Me Too!" << std::endl;
                break;
            }
            else 
            {
                buf[n] = 0;
                std::cout << "Client Say: " << buf << std::endl;
            }
        }
    }

    // 关闭管道文件描述符
    void Close()
    {
        if(_fd>0)
            close(_fd);
    }

private:
    std::string _path;
    std::string _name;
    std::string _fifoname;
    int _fd; // 管道文件描述符（-1表示未打开）
};