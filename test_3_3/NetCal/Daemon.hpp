#pragma once

#include<iostream>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>
#include"Log.hpp"
#include"Common.hpp"

using namespace LogModule;

const std::string dev = "/dev/null";

void Daemon(int nochdir,int noclose)
{
    signal(SIGPIPE, SIG_IGN);
    signal(SIGCHLD, SIG_IGN);

    if(fork()>0)
        exit(0);

    setsid();

    if(nochdir==0)
        chdir("/");
    
    if(noclose==0)
    {
        int fd = ::open(dev.c_str(), O_RDWR);
        if(fd<0)
        {
            LOG(LogLevel::FATAL) << "open " << dev << " errno";
            exit(OPEN_ERR);
        }
        else 
        {
            dup2(fd, 0);
            dup2(fd, 1);
            dup2(fd, 2);
            close(fd);
        }
    }
}