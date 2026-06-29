// #include <iostream>
// #include <chrono>
// #include <random>
// #include <string>
// #include <sstream>
// #include <atomic>
// #include <iomanip>

// static std::string uuid()
// {
//     std::stringstream ss;

//     // 第一段：8 个随机字节 → 十六进制，第 4、6 字节前插入 '-'
//     std::random_device rd;                                   // 1. 构造一个机器随机数对象
//     std::mt19937 generator(rd());                            // 2. 以机器随机数为种子构造伪随机数对象
//     std::uniform_int_distribution<int> distribution(0, 255); // 3. 构造限定数据范围的对象
//     for (int i = 0; i < 8; i++)                              // 4. 生成8个随机数，按照特定格式组织成为16进制数字字符的字符串
//     {
//         if (i == 4 || i == 6)
//             ss << "-";
//         ss << std::setw(2) << std::setfill('0') << std::hex << distribution(generator);
//     }
//     ss << "-";

//     // 第二段：进程内原子递增序号（8 字节大端十六进制），彻底避免碰撞
//     static std::atomic<size_t> seq(1); // 00 00 00 00 00 00 00 01
//     size_t cur = seq.fetch_add(1);
//     for (int i = 7; i >= 0; i--)
//     {
//         if (i == 5)
//             ss << "-";
//         ss << std::setw(2) << std::setfill('0') << std::hex << ((cur >> (i * 8)) & 0xFF);
//     }
//     return ss.str();
// }

// int main()
// {
//     for (int i = 0; i < 10; i++)
//     {
//         std::cout << uuid() << std::endl;
//     }
//     return 0;
// }

