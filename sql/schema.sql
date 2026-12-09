-- ============================================================
-- bank_sim · MySQL 8.0 建库建表脚本（12 张表）
--
-- 【DataGrip 执行步骤】
--   1) 左侧 Database 面板选中你的 MySQL 连接（选服务器节点，不要选某个 schema）
--   2) 右键 → New → Query Console，或用 File → Open 打开本文件后关联该连接
--   3) Ctrl+A 全选本文件 → Ctrl+Enter / 点击 Execute（务必全选，不要只执行一段）
--   4) 刷新连接，展开 bank_sim 即可看到 12 张表
--   5) 可选：执行 sql/seed_demo.sql 插入演示数据，验证表可读可写
--
-- 【为什么全部标识符加反引号】
--   WINDOW 在 MySQL 8.0.2 起是保留字（窗口函数），原脚本
--   `CREATE TABLE window (...)` 不加引号会报 ERROR 1064 (42000)。
--   count 是内置函数名，time/type/hour/state 等为普通关键字。
--   统一用反引号包裹，彻底规避保留字与函数名歧义，保证一次执行成功。
--
-- 【设计口径】
--   * 12 张表字段与 entity/ 下 12 个实体一一对应（驼峰 → 下划线）。
--   * 所有从表的 run_id 是逻辑外键，指向 simulation_result.id：
--     一次仿真 = 一条 simulation_result，明细按 run_id 落在各从表。
--     按设计文档只做逻辑关联，未建物理 FOREIGN KEY，方便你分批插入调试。
--   * IF NOT EXISTS 幂等，可重复执行，不会删除已有表和数据。
--   * 本脚本只负责建库建表；C++ 程序与数据库的连接、写入由你自行实现。
-- ============================================================

CREATE DATABASE IF NOT EXISTS `bank_sim`
  DEFAULT CHARACTER SET utf8mb4
  DEFAULT COLLATE utf8mb4_0900_ai_ci;
USE `bank_sim`;

-- 甲 · S1 输入与配置域 ----------------------------------------
CREATE TABLE IF NOT EXISTS `simulation_config` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `window_count` INT NOT NULL,
  `special_window_count` INT NOT NULL,
  `open_minute` INT NOT NULL,
  `close_minute` INT NOT NULL,
  `general_min` INT NOT NULL, `general_max` INT NOT NULL,
  `special_min` INT NOT NULL, `special_max` INT NOT NULL,
  `general_arrival_mean` DOUBLE NOT NULL,
  `special_arrival_mean` DOUBLE NOT NULL,
  `seed` BIGINT UNSIGNED NOT NULL,
  `serve_until_empty` TINYINT(1) NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

CREATE TABLE IF NOT EXISTS `input_record` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,                 -- → simulation_result.id
  `arrive_time` INT NOT NULL,
  `type` TINYINT NOT NULL,
  `duration` INT NOT NULL,
  `has_duration` TINYINT(1) NOT NULL,
  INDEX `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- 乙 · S2 仿真与派号域 ----------------------------------------
CREATE TABLE IF NOT EXISTS `customer` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,
  `ticket` INT NOT NULL,
  `type` TINYINT NOT NULL,
  `arrive_time` INT NOT NULL,
  `start_time` INT, `end_time` INT,
  `window_id` INT,
  `planned_duration` INT,
  `state` TINYINT NOT NULL,
  `is_deleted` TINYINT(1) NOT NULL DEFAULT 0,
  INDEX `idx_run` (`run_id`), INDEX `idx_ticket` (`ticket`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

CREATE TABLE IF NOT EXISTS `event` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,
  `time` INT NOT NULL, `seq` INT NOT NULL,
  `kind` TINYINT NOT NULL,
  `customer_id` INT,
  `type` TINYINT,
  INDEX `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- 注意：window 是 MySQL 8.0 保留字，必须写成 `window`
-- 本表存仿真结束后的窗口快照（对应 entity/WindowSnapshot.h），非运行时状态
CREATE TABLE IF NOT EXISTS `window` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,
  `special_capable` TINYINT(1) NOT NULL,
  `served_general` INT DEFAULT 0, `served_special` INT DEFAULT 0,
  `borrowed_for_general` INT DEFAULT 0, `busy_minutes` INT DEFAULT 0,
  INDEX `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

CREATE TABLE IF NOT EXISTS `queue_sample` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,
  `time` INT NOT NULL,
  `general_size` INT NOT NULL, `special_size` INT NOT NULL,
  INDEX `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

CREATE TABLE IF NOT EXISTS `simulation_result` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,   -- 即 run_id，其他表的外键基准
  `config_id` INT,
  `input_description` VARCHAR(255), `input_file` VARCHAR(255),
  `peak_general` INT, `peak_special` INT,
  `general_queue_area` DOUBLE, `special_queue_area` DOUBLE,
  `observation_minutes` INT, `total_arrived` INT,
  `event_log` LONGTEXT,                  -- eventLog 序列化（JSON / 文本）
  `created_at` TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- 丙 · S3 统计与数据服务域 ------------------------------------
CREATE TABLE IF NOT EXISTS `simulation_report` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,
  `open_minute` INT, `close_minute` INT,
  `observation_minutes` INT, `last_leave_time` INT,
  `total_arrived` INT, `total_served` INT, `total_unserved` INT,
  `peak_general` INT, `peak_special` INT,
  `avg_queue_general` DOUBLE, `avg_queue_special` DOUBLE,
  `window_utilization` DOUBLE,
  INDEX `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

CREATE TABLE IF NOT EXISTS `type_stat` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,
  `category` VARCHAR(16) NOT NULL,       -- general / special / all
  `count` INT, `sum_wait` BIGINT, `sum_dwell` BIGINT, `sum_dwell_sq` BIGINT,
  `max_wait` INT, `max_dwell` INT, `min_dwell` INT,
  INDEX `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

CREATE TABLE IF NOT EXISTS `hour_bucket` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,
  `hour` INT NOT NULL,
  `general_count` INT, `special_count` INT,
  INDEX `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

CREATE TABLE IF NOT EXISTS `sensitivity_row` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,
  `windows` INT, `special_windows` INT, `report_id` INT,
  INDEX `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

CREATE TABLE IF NOT EXISTS `history_correction` (
  `id` INT AUTO_INCREMENT PRIMARY KEY,
  `run_id` INT NOT NULL,
  `ticket` INT NOT NULL,
  `field` VARCHAR(64), `old_value` VARCHAR(255), `new_value` VARCHAR(255),
  `reason` VARCHAR(255), `op_time` VARCHAR(32),
  INDEX `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- ============================================================
-- 执行完后可用以下语句自检（可选，单独执行）：
--   SHOW TABLES;
--   SELECT COUNT(*) AS table_count FROM information_schema.tables
--     WHERE table_schema = 'bank_sim';   -- 应为 12
--   SHOW CREATE TABLE `window`\G
-- ============================================================
