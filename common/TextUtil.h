#pragma once
// 甲 · S1 输入与配置域 / common 横切
// 配置文件、CSV 文件、人工输入三处都要做同样的文本处理，所以放在这里统一用。
// 写法尽量简单：只用标准库最基础的东西，解析失败返回 false，不抛异常。
#include <sstream>
#include <string>

namespace neu::bank::common {

// 去掉首尾的空格、制表符和 Windows 换行留下的 \r
inline std::string trim(const std::string& text) {
    std::string::size_type begin = 0;
    std::string::size_type end = text.size();
    while (begin < end) {
        char c = text[begin];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') break;
        ++begin;
    }
    while (end > begin) {
        char c = text[end - 1];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') break;
        --end;
    }
    return text.substr(begin, end - begin);
}

// 字符串转整数：整串都要是数字才算成功（"480" 成功，"4x0" 失败）
inline bool parseInt(const std::string& text, int& value) {
    std::string s = trim(text);
    if (s.empty()) return false;

    std::istringstream in(s);
    int number = 0;
    in >> number;
    if (in.fail()) return false;

    // 数字后面还跟着别的字符，也算失败
    char rest = 0;
    if (in >> rest) return false;

    value = number;
    return true;
}

// 字符串转小数：读 generalArrivalMean / specialArrivalMean 用
inline bool parseDouble(const std::string& text, double& value) {
    std::string s = trim(text);
    if (s.empty()) return false;

    std::istringstream in(s);
    double number = 0.0;
    in >> number;
    if (in.fail()) return false;

    char rest = 0;
    if (in >> rest) return false;

    value = number;
    return true;
}

} // namespace neu::bank::common
