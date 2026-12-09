# view 层（前端层）—— 冻结

本层**不参与本次分工、不实现、不改动**（对应设计要求「前端暂时不分，集中于前两者」「view 层别管」）。

保留此文件夹是为了让四层架构在目录上完整：`entity/` → `dao/` → `service/` → `view/`。

设计类图中登记、本次冻结的 4 个类：

- `ReportWriter` —— 结果导出（原 CSV/TXT；四层方案下改由 DAO 写 MySQL）
- `IView` —— 视图接口
- `ConsoleView` —— 控制台界面
- `AppController` —— 装配 / 编排（职责已收敛到 Service 层）

参考项目 `neusoft-double_UI` 里的 AI API 接口（`YuanQiClient`、`AiAssistantPanel`）**不纳入任何一层**。

当前 `main.cpp` 是临时装配入口（不属于四层），仅做冒烟演示；等 view 层解冻后由 `AppController` 接管。
