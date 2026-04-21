#pragma once

#include <iostream>
#include <string>
#include <memory>
#include <functional>
#include <sys/types.h>
#include <sys/socket.h>

#include "Log.hpp"
#include "Common.hpp"
#include "InetAddr.hpp"
#include "Connection.hpp"

using namespace LogModule;

#define SIZE 1024

// 普通sockfd的封装
class Channel : public Connection
{
public:
    Channel(int sockfd,const InetAddr& client):_sockfd(sockfd),_client_addr(client)
    {
        SetNonBlock(_sockfd);
    }

    void Recver() override
    {
        char buffer[SIZE];
        while(true)
        {
            buffer[0] = 0;
            ssize_t n = recv(_sockfd,buffer,sizeof(buffer)-1,0)
            if(n>0)
            {
                buffer[n] = 0;
                _inbuffer += buffer; // 接受缓冲区中,入队列的过程
            }
        }
    }

private:
    int _sockfd;
    std::string _inbuffer; // 充当缓冲区,vector<char>
    std::string _outbuffer;
    InetAddr _client_addr;
};