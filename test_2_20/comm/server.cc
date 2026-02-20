#include"comm.hpp"

int main()
{
    // 服务端读, 服务端创建管道
    NameFifo fifo(PATH, FILENAME);  
    FileOper readerfile(PATH, FILENAME); 
    readerfile.OpenForRead();
    readerfile.Read();
    readerfile.Close();

    return 0;
}

