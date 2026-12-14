-- bank_sim · MySQL 8.0（utf8mb4）
-- 用 DataGrip 打开本文件执行；12 张表以 run_id 关联一次仿真。
-- 驼峰字段 ↔ 下划线列名由 dao/BaseDaoImpl 负责映射。
CREATE DATABASE IF NOT EXISTS bank_sim DEFAULT CHARACTER SET utf8mb4;
USE bank_sim;

-- 甲 · S1 输入与配置域
CREATE TABLE IF NOT EXISTS simulation_config (
  id INT AUTO_INCREMENT PRIMARY KEY,
  window_count INT NOT NULL,
  special_window_count INT NOT NULL,
  open_minute INT NOT NULL,
  close_minute INT NOT NULL,
  general_min INT NOT NULL, general_max INT NOT NULL,
  special_min INT NOT NULL, special_max INT NOT NULL,
  general_arrival_mean DOUBLE NOT NULL,
  special_arrival_mean DOUBLE NOT NULL,
  seed BIGINT UNSIGNED NOT NULL,
  serve_until_empty TINYINT(1) NOT NULL DEFAULT 1,
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS input_record (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  arrive_time INT NOT NULL,
  type TINYINT NOT NULL,
  duration INT NOT NULL,
  has_duration TINYINT(1) NOT NULL,
  INDEX idx_run (run_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 乙 · S2 仿真与派号域
CREATE TABLE IF NOT EXISTS customer (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  ticket INT NOT NULL,
  type TINYINT NOT NULL,
  arrive_time INT NOT NULL,
  start_time INT, end_time INT,
  window_id INT,
  planned_duration INT,
  state TINYINT NOT NULL,
  is_deleted TINYINT(1) NOT NULL DEFAULT 0,
  INDEX idx_run (run_id), INDEX idx_ticket (ticket)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS event (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  time INT NOT NULL, seq INT NOT NULL,
  kind TINYINT NOT NULL,
  customer_id INT,
  type TINYINT,
  INDEX idx_run (run_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 注意：window 是 MySQL 8.0 的保留字（窗口函数），表名必须加反引号，
-- 否则 CREATE TABLE 直接 1064 语法错误。代码侧 BaseDaoImpl 用 ident() 自动包裹，无需处理。
CREATE TABLE IF NOT EXISTS `window` (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  special_capable TINYINT(1) NOT NULL,
  served_general INT DEFAULT 0, served_special INT DEFAULT 0,
  borrowed_for_general INT DEFAULT 0, busy_minutes INT DEFAULT 0,
  INDEX idx_run (run_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS queue_sample (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  time INT NOT NULL,
  general_size INT NOT NULL, special_size INT NOT NULL,
  INDEX idx_run (run_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS simulation_result (
  id INT AUTO_INCREMENT PRIMARY KEY,          -- 即 run_id
  config_id INT,
  input_description VARCHAR(255), input_file VARCHAR(255),
  peak_general INT, peak_special INT,
  general_queue_area DOUBLE, special_queue_area DOUBLE,
  observation_minutes INT, total_arrived INT,
  event_log LONGTEXT,
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 丙 · S3 统计与数据服务域
CREATE TABLE IF NOT EXISTS simulation_report (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  open_minute INT, close_minute INT,
  observation_minutes INT, last_leave_time INT,
  total_arrived INT, total_served INT, total_unserved INT,
  peak_general INT, peak_special INT,
  avg_queue_general DOUBLE, avg_queue_special DOUBLE,
  window_utilization DOUBLE,
  INDEX idx_run (run_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS type_stat (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  category VARCHAR(16) NOT NULL,            -- general / special / all
  count INT, sum_wait BIGINT, sum_dwell BIGINT, sum_dwell_sq BIGINT,
  max_wait INT, max_dwell INT, min_dwell INT,
  INDEX idx_run (run_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS hour_bucket (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  hour INT NOT NULL,
  general_count INT, special_count INT,
  INDEX idx_run (run_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS sensitivity_row (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  windows INT, special_windows INT, report_id INT,
  INDEX idx_run (run_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS history_correction (
  id INT AUTO_INCREMENT PRIMARY KEY,
  run_id INT NOT NULL,
  ticket INT NOT NULL,
  field VARCHAR(64), old_value VARCHAR(255), new_value VARCHAR(255),
  reason VARCHAR(255), op_time VARCHAR(32),
  INDEX idx_run (run_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
