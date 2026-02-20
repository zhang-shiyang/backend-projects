#include "comm.hpp"

int main()
{
    // 客户端写
    FileOper writerfile(PATH, FILENAME); 
    writerfile.OpenForWrite();
    writerfile.Write();

    return 0;
}