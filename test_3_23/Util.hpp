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
        std::ifstream in(filename, std::ios::binary);
        if (!in.is_open()) 
            return -1;

        // 跳到文件末尾
        in.seekg(0, std::ios::end);
        // 获取当前位置（即文件大小）
        int size = in.tellg();
        in.close();

        return size;
    }

    // 获取文件全部内容    出参out
    static bool ReadFileContent(const std::string &filename, std::string *out)
    {
        int size = FileSize(filename); 
        if (size<=0)
            return false;

        std::ifstream in(filename); 
        if (!in.is_open()) 
            return false;

        out->resize(size);
        in.read((char *)out->c_str(), size); 
        in.close();
        
        return true;
    }

    // 按分隔符截取一行   出参out
    static bool ReadOneLine(std::string &bigstr, std::string *out, const std::string &sep)
    {
        size_t pos = bigstr.find(sep);
        if (pos == std::string::npos) 
            return false;

        *out = bigstr.substr(0, pos);
        bigstr.erase(0, pos + sep.size());

        return true; 
    }
};
