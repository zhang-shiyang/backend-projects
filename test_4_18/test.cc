#include<iostream>
#include<string>
#include<mysql/mysql.h>

const std::string host = "localhost";
const std::string user = "zsy";
const std::string passwd = "123456";
const std::string db = "conn";
const unsigned int port = 8080;

int main()
{
    //std::cout << "mysql client version: " << mysql_get_client_info() << std::endl;
    MYSQL *my = mysql_init(nullptr);
    if(nullptr==my)
    {
        std::cerr << "init MySQL error" << std::endl;
        return 1;
    }

    if(mysql_real_connect(my,host.c_str(),user.c_str(),passwd.c_str(),db.c_str(),port,nullptr,0)==nullptr)
    {
        std::cerr << "connect MySQL error" << std::endl;
        return 2;
    }
    mysql_set_character_set(my, "utf8");
    //std::string sql = "update user set name='Jimmy' where id=3";
    //std::string sql = "insert into user (name,age,telphone) values('李四',19,'604321')";
    //std::string sql = "delete from user where id = 4";
    std::string sql = "select * from user";

    int n = mysql_query(my, sql.c_str());
    if(n==0)
    {
        std::cout << sql << " success" << std::endl;
    }
    else 
    {
        std::cout << sql << " failed" << std::endl;
        return 3;
    }

    MYSQL_RES *res = mysql_store_result(my);
    if(nullptr == res)
    {
        std::cerr << "mysql_store_result error" << std::endl;
        return 4;
    }

    // std::string sql; 
    // while(true)
    // {
    //     std::cout << "MySQL>>> ";
    //     if(!std::getline(std::cin,sql)||sql=="quit")
    //     {
    //         std::cout << "bye bye" << std::endl;
    //         break;
    //     }
    //     int n = mysql_query(my, sql.c_str());
    //     if(n==0)
    //     {
    //         std::cout << sql << " success: " << n << std::endl;
    //     }
    //     else
    //     {
    //         std::cerr << sql << " failed: " << n << std::endl;
    //     }
    // }

    mysql_close(my);

    return 0;
}