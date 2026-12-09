-- ============================================================
-- bank_sim · 可选演示数据（seed）
--
-- 目的：在 DataGrip 里建完表后，插一批数据让 12 张表都能看到行，
--       顺便验证表结构、字符集与 run_id 关联是否正确。
-- 前提：先执行 sql/schema.sql 建库建表。
-- 说明：本文件完全可选，不执行也不影响建表；数据占用 run_id = 1，
--       你后续用 C++ 程序写入时若也从 1 开始，请先执行文件末尾的清理语句。
-- ============================================================
USE `bank_sim`;

-- 甲 · 配置与输入
INSERT INTO `simulation_config`
  (`id`, `window_count`, `special_window_count`, `open_minute`, `close_minute`,
   `general_min`, `general_max`, `special_min`, `special_max`,
   `general_arrival_mean`, `special_arrival_mean`, `seed`, `serve_until_empty`)
VALUES
  (1, 4, 1, 0, 480, 1, 5, 1, 15, 4.0, 12.0, 20261209, 1);

INSERT INTO `input_record`
  (`run_id`, `arrive_time`, `type`, `duration`, `has_duration`) VALUES
  (1, 0,  0, 3, 1),
  (1, 2,  0, 5, 1),
  (1, 5,  1, 9, 1);

-- 乙 · 仿真主表与明细
INSERT INTO `simulation_result`
  (`id`, `config_id`, `input_description`, `input_file`,
   `peak_general`, `peak_special`, `general_queue_area`, `special_queue_area`,
   `observation_minutes`, `total_arrived`, `event_log`)
VALUES
  (1, 1, '演示：3 位客户 / 4 窗口', 'data/customers_sample.csv',
   1, 1, 4.0, 2.0, 14, 3, '[{"time":0,"kind":0,"customerId":1}]');

INSERT INTO `customer`
  (`run_id`, `ticket`, `type`, `arrive_time`, `start_time`, `end_time`,
   `window_id`, `planned_duration`, `state`, `is_deleted`) VALUES
  (1, 1, 0, 0, 0, 3,  1, 3, 2, 0),
  (1, 2, 0, 2, 3, 8,  2, 5, 2, 0),
  (1, 3, 1, 5, 5, 14, 4, 9, 2, 0);

INSERT INTO `event`
  (`run_id`, `time`, `seq`, `kind`, `customer_id`, `type`) VALUES
  (1, 0, 1, 0, 1, 0),
  (1, 2, 2, 0, 2, 0),
  (1, 5, 3, 0, 3, 1);

INSERT INTO `window`
  (`run_id`, `special_capable`, `served_general`, `served_special`,
   `borrowed_for_general`, `busy_minutes`) VALUES
  (1, 0, 1, 0, 0, 3),
  (1, 0, 1, 0, 0, 5),
  (1, 0, 0, 0, 0, 0),
  (1, 1, 0, 1, 0, 9);

INSERT INTO `queue_sample` (`run_id`, `time`, `general_size`, `special_size`) VALUES
  (1, 1, 1, 0),
  (1, 5, 0, 1),
  (1, 14, 0, 0);

-- 丙 · 报表与查询侧
INSERT INTO `simulation_report`
  (`run_id`, `open_minute`, `close_minute`, `observation_minutes`, `last_leave_time`,
   `total_arrived`, `total_served`, `total_unserved`, `peak_general`, `peak_special`,
   `avg_queue_general`, `avg_queue_special`, `window_utilization`)
VALUES
  (1, 0, 14, 14, 14, 3, 3, 0, 1, 1, 0.286, 0.143, 0.304);

INSERT INTO `type_stat`
  (`run_id`, `category`, `count`, `sum_wait`, `sum_dwell`, `sum_dwell_sq`,
   `max_wait`, `max_dwell`, `min_dwell`) VALUES
  (1, 'general', 2, 1, 8, 34, 1, 5, 3),
  (1, 'special', 1, 0, 9, 81, 0, 9, 9),
  (1, 'all',     3, 1, 17, 115, 1, 9, 3);

INSERT INTO `hour_bucket` (`run_id`, `hour`, `general_count`, `special_count`) VALUES
  (1, 0, 2, 1);

INSERT INTO `sensitivity_row`
  (`run_id`, `windows`, `special_windows`, `report_id`) VALUES
  (1, 4, 1, 1);

INSERT INTO `history_correction`
  (`run_id`, `ticket`, `field`, `old_value`, `new_value`, `reason`, `op_time`) VALUES
  (1, 3, 'planned_duration', '9', '10', '演示：修正特殊业务时长', '2026-12-09 21:00:00');

-- ============================================================
-- 验证（可选，单独执行）：
--   SELECT 'customer' AS tbl, COUNT(*) AS n FROM `customer`
--   UNION ALL SELECT 'window', COUNT(*) FROM `window`
--   UNION ALL SELECT 'type_stat', COUNT(*) FROM `type_stat`;
--
-- 清理演示数据（需要时取消注释后执行，注意顺序：先从表后主表）：
-- DELETE FROM `history_correction` WHERE `run_id` = 1;
-- DELETE FROM `sensitivity_row`   WHERE `run_id` = 1;
-- DELETE FROM `hour_bucket`       WHERE `run_id` = 1;
-- DELETE FROM `type_stat`         WHERE `run_id` = 1;
-- DELETE FROM `simulation_report` WHERE `run_id` = 1;
-- DELETE FROM `queue_sample`      WHERE `run_id` = 1;
-- DELETE FROM `window`            WHERE `run_id` = 1;
-- DELETE FROM `event`             WHERE `run_id` = 1;
-- DELETE FROM `customer`          WHERE `run_id` = 1;
-- DELETE FROM `input_record`      WHERE `run_id` = 1;
-- DELETE FROM `simulation_result` WHERE `id` = 1;
-- DELETE FROM `simulation_config` WHERE `id` = 1;
-- ============================================================
