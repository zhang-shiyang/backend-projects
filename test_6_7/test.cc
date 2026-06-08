#include <iostream>
#include <string>
#include <cctype>
#include <unistd.h>
using namespace std;

int main()
{
    string s;
    cin >> s;
    int len = s.size();

    // 统计各类字符数量
    int lower = 0, upper = 0, digit = 0, symbol = 0;
    for (char c : s)
    {
        if (islower(c))
            lower++;
        else if (isupper(c))
            upper++;
        else if (isdigit(c))
            digit++;
        else
            symbol++; // 剩下的都是符号
    }

    // 1. 长度得分
    int score_len = 0;
    if (len <= 4)
        score_len = 5;
    else if (len <= 7)
        score_len = 10;
    else
        score_len = 25;

    // 2. 字母得分
    int score_char = 0;
    if ((lower + upper) == 0)
        score_char = 0;
    else if (lower > 0 && upper > 0)
        score_char = 20; // 大小写混合
    else
        score_char = 10; // 全小写或全大写

    // 3. 数字得分
    int score_digit = 0;
    if (digit == 0)
        score_digit = 0;
    else if (digit == 1)
        score_digit = 10;
    else
        score_digit = 20;

    // 4. 符号得分
    int score_symbol = 0;
    if (symbol == 0)
        score_symbol = 0;
    else if (symbol == 1)
        score_symbol = 10;
    else
        score_symbol = 25;

    // 5. 奖励分(最高的一项)
    int score_bonus = 0;
    bool hasChar = ((lower + upper) > 0);
    bool hasUpper = (upper > 0);
    bool hasLower = (lower > 0);
    bool hasDigit = (digit > 0);
    bool hasSymbol = (symbol > 0);
    if (hasUpper && hasLower && hasDigit && hasSymbol)
        score_bonus = 5;
    else if (hasChar && hasDigit && hasSymbol)
        score_bonus = 3;
    else if (hasChar && hasDigit)
        score_bonus = 2;
    else
        score_bonus = 0;

    // 总分
    int total = score_len + score_char + score_digit + score_symbol + score_bonus;
    // 判断等级
    string res;
    if (total >= 90)
        res = "VERY_SECURE";
    else if (total >= 80)
        res = "SECURE";
    else if (total >= 70)
        res = "VERY_STRONG";
    else if (total >= 60)
        res = "STRONG";
    else if (total >= 50)
        res = "AVERAGE";
    else if (total >= 25)
        res = "WEAK";
    else
        res = "VERY_WEAK";

    cout << res << endl;
    return 0;
}
// 64 位输出请用 printf("%lld")