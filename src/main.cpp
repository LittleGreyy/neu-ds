// main.cpp —— 程序入口
//
// Windows 控制台默认使用 GBK 代码页，直接输出 UTF-8 中文会乱码，
// 因此启动时把输入/输出代码页切换为 UTF-8（源文件本身以 UTF-8 保存）。
#include <iostream>

#include "bank/App.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);

    bank::App app;
    return app.run(argc, argv);
}
