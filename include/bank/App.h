// App.h —— 应用层：交互界面与业务流程编排
//
// 分两层：Bank 只懂“怎么算”，App 负责“算完给谁看、怎么改参数”。
// 这样单元测试可以直接驱动 Bank，不必穿过命令行界面。
#pragma once

#include <memory>
#include <string>

#include "bank/Config.h"
#include "bank/History.h"
#include "bank/InputSource.h"

namespace bank {

class App {
public:
    int run(int argc, char** argv);

private:
    // ---- 交互 ----
    void interactiveLoop();
    void printHeader() const;

    // ---- 业务动作 ----
    bool doRandomRun();
    bool doFileRun(const std::string& path);
    bool doManualRun();
    bool simulate(std::unique_ptr<InputSource> source, const std::string& sourceFile);
    void showLastReport();
    void queryMenu();
    void configMenu();
    void updateMenu();
    void exportMenu();
    void compareMenu();

    SimulationConfig cfg_;
    History history_;
    std::string outDir_ = "out";
};

} // namespace bank
