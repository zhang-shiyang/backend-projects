#pragma once

#include <iostream>
#include <fstream>
#include <string>

// 通用工具类
class Util
{
public:
    // 获取文件大小
    static int FileSize(const std::string &filename)
    {
        // 以二进制方式打开文件
        std::ifstream in(filename, std::ios::binary);
        if (!in.is_open()) // 失败返回-1
            return -1;
        in.seekg(0, in.beg);       // 定位到文件开头
        int filesize = in.tellg(); // 获取当前偏移量(文件大小)
        in.seekg(0, in.beg);       // 重置文件指针
        in.close();                // 关闭文件

        return filesize;
    }

    // 读取文件内容
    static bool ReadFileContent(const std::string &filename, std::string *out)
    {
        int filesize = FileSize(filename); // 获取文件大小
        if (filesize > 0)
        {
            std::ifstream in(filename);
            if (!in.is_open()) // 打开失败返回false
                return false;
            out->resize(filesize);                     // 设置输出缓冲区大小
            in.read((char *)(out->c_str()), filesize); // 读取文件全部内容
            in.close();
        }
        else
        {
            return false; // 文件大小异常
        }

        return true; // 读取成功
    }

    // 按分隔符截取一行
    static bool ReadOneLine(std::string &bigstr, std::string *out, const std::string &sep) // \r\n
    {
        // 查找分隔符位置
        auto pos = bigstr.find(sep);
        if (pos == std::string::npos) // 未找到分隔符
            return false;

        *out = bigstr.substr(0, pos); // 截取子串
        bigstr.erase(0, pos + sep.size()); // 删除已读取的内容

        return true; 
    }
};
