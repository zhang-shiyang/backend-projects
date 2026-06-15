#include <iostream>
#include <string>
#include <jsoncpp/json/json.h>

int main()
{
    Json::Value root;
    root["name"] = "joe";
    root["sex"] = "男";

    Json::StyledWriter writer;
    std::string s = writer.write(root);

    std::cout << s << std::endl;

    return 0;
}


// #include <iostream>
// #include <string>
// #include <jsoncpp/json/json.h>

// int main()
// {
//     Json::Value root;
//     root["name"] = "joe";
//     root["sex"] = "男";

//     Json::StreamWriterBuilder builder;
//     auto writer = builder.newStreamWriter();
//     writer->write(root, &std::cout);

//     std::cout << std::endl;
//     return 0;
// }


// #include <iostream>
// #include <string>
// #include <jsoncpp/json/json.h>

// int main()
// {
//     std::string json_str = R"({"name":"张三","age":30})";
//     Json::Reader reader;
//     Json::Value root;

//     // 解析
//     bool ok = reader.parse(json_str, root);
//     if(!ok)
//     {
//         std::cout << reader.getFormattedErrorMessages() << std::endl;
//         return 1;
//     }

//     // 取值
//     std::string name = root["name"].asString();
//     int age = root["age"].asInt();

//     std::cout << "name: " << name << std::endl;
//     std::cout << "age: " << age << std::endl;
//     return 0;
// }