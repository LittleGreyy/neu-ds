-- MySQL dump 10.13  Distrib 8.0.46, for Win64 (x86_64)
--
-- Host: localhost    Database: bank_sim
-- ------------------------------------------------------
-- Server version	8.0.46

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!50503 SET NAMES utf8mb4 */;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;

--
-- Table structure for table `customer`
--

DROP TABLE IF EXISTS `customer`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `customer` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `ticket` int NOT NULL,
  `type` tinyint NOT NULL,
  `arrive_time` int NOT NULL,
  `start_time` int DEFAULT NULL,
  `end_time` int DEFAULT NULL,
  `window_id` int DEFAULT NULL,
  `planned_duration` int DEFAULT NULL,
  `state` tinyint NOT NULL,
  `is_deleted` tinyint(1) NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`),
  KEY `idx_ticket` (`ticket`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `customer`
--

LOCK TABLES `customer` WRITE;
/*!40000 ALTER TABLE `customer` DISABLE KEYS */;
/*!40000 ALTER TABLE `customer` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `event`
--

DROP TABLE IF EXISTS `event`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `event` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `time` int NOT NULL,
  `seq` int NOT NULL,
  `kind` tinyint NOT NULL,
  `customer_id` int DEFAULT NULL,
  `type` tinyint DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `event`
--

LOCK TABLES `event` WRITE;
/*!40000 ALTER TABLE `event` DISABLE KEYS */;
/*!40000 ALTER TABLE `event` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `history_correction`
--

DROP TABLE IF EXISTS `history_correction`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `history_correction` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `ticket` int NOT NULL,
  `field` varchar(64) DEFAULT NULL,
  `old_value` varchar(255) DEFAULT NULL,
  `new_value` varchar(255) DEFAULT NULL,
  `reason` varchar(255) DEFAULT NULL,
  `op_time` varchar(32) DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `history_correction`
--

LOCK TABLES `history_correction` WRITE;
/*!40000 ALTER TABLE `history_correction` DISABLE KEYS */;
/*!40000 ALTER TABLE `history_correction` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `hour_bucket`
--

DROP TABLE IF EXISTS `hour_bucket`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `hour_bucket` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `hour` int NOT NULL,
  `general_count` int DEFAULT NULL,
  `special_count` int DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `hour_bucket`
--

LOCK TABLES `hour_bucket` WRITE;
/*!40000 ALTER TABLE `hour_bucket` DISABLE KEYS */;
/*!40000 ALTER TABLE `hour_bucket` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `input_record`
--

DROP TABLE IF EXISTS `input_record`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `input_record` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `arrive_time` int NOT NULL,
  `type` tinyint NOT NULL,
  `duration` int NOT NULL,
  `has_duration` tinyint(1) NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `input_record`
--

LOCK TABLES `input_record` WRITE;
/*!40000 ALTER TABLE `input_record` DISABLE KEYS */;
/*!40000 ALTER TABLE `input_record` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `queue_sample`
--

DROP TABLE IF EXISTS `queue_sample`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `queue_sample` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `time` int NOT NULL,
  `general_size` int NOT NULL,
  `special_size` int NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `queue_sample`
--

LOCK TABLES `queue_sample` WRITE;
/*!40000 ALTER TABLE `queue_sample` DISABLE KEYS */;
/*!40000 ALTER TABLE `queue_sample` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `sensitivity_row`
--

DROP TABLE IF EXISTS `sensitivity_row`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `sensitivity_row` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `windows` int DEFAULT NULL,
  `special_windows` int DEFAULT NULL,
  `report_id` int DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `sensitivity_row`
--

LOCK TABLES `sensitivity_row` WRITE;
/*!40000 ALTER TABLE `sensitivity_row` DISABLE KEYS */;
/*!40000 ALTER TABLE `sensitivity_row` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `simulation_config`
--

DROP TABLE IF EXISTS `simulation_config`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `simulation_config` (
  `id` int NOT NULL AUTO_INCREMENT,
  `window_count` int NOT NULL,
  `special_window_count` int NOT NULL,
  `open_minute` int NOT NULL,
  `close_minute` int NOT NULL,
  `general_min` int NOT NULL,
  `general_max` int NOT NULL,
  `special_min` int NOT NULL,
  `special_max` int NOT NULL,
  `general_arrival_mean` double NOT NULL,
  `special_arrival_mean` double NOT NULL,
  `seed` bigint unsigned NOT NULL,
  `serve_until_empty` tinyint(1) NOT NULL DEFAULT '1',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `simulation_config`
--

LOCK TABLES `simulation_config` WRITE;
/*!40000 ALTER TABLE `simulation_config` DISABLE KEYS */;
/*!40000 ALTER TABLE `simulation_config` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `simulation_report`
--

DROP TABLE IF EXISTS `simulation_report`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `simulation_report` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `open_minute` int DEFAULT NULL,
  `close_minute` int DEFAULT NULL,
  `observation_minutes` int DEFAULT NULL,
  `last_leave_time` int DEFAULT NULL,
  `total_arrived` int DEFAULT NULL,
  `total_served` int DEFAULT NULL,
  `total_unserved` int DEFAULT NULL,
  `peak_general` int DEFAULT NULL,
  `peak_special` int DEFAULT NULL,
  `avg_queue_general` double DEFAULT NULL,
  `avg_queue_special` double DEFAULT NULL,
  `window_utilization` double DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `simulation_report`
--

LOCK TABLES `simulation_report` WRITE;
/*!40000 ALTER TABLE `simulation_report` DISABLE KEYS */;
/*!40000 ALTER TABLE `simulation_report` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `simulation_result`
--

DROP TABLE IF EXISTS `simulation_result`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `simulation_result` (
  `id` int NOT NULL AUTO_INCREMENT,
  `config_id` int DEFAULT NULL,
  `input_description` varchar(255) DEFAULT NULL,
  `input_file` varchar(255) DEFAULT NULL,
  `peak_general` int DEFAULT NULL,
  `peak_special` int DEFAULT NULL,
  `general_queue_area` double DEFAULT NULL,
  `special_queue_area` double DEFAULT NULL,
  `observation_minutes` int DEFAULT NULL,
  `total_arrived` int DEFAULT NULL,
  `event_log` longtext,
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `simulation_result`
--

LOCK TABLES `simulation_result` WRITE;
/*!40000 ALTER TABLE `simulation_result` DISABLE KEYS */;
/*!40000 ALTER TABLE `simulation_result` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `type_stat`
--

DROP TABLE IF EXISTS `type_stat`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `type_stat` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `category` varchar(16) NOT NULL,
  `count` int DEFAULT NULL,
  `sum_wait` bigint DEFAULT NULL,
  `sum_dwell` bigint DEFAULT NULL,
  `sum_dwell_sq` bigint DEFAULT NULL,
  `max_wait` int DEFAULT NULL,
  `max_dwell` int DEFAULT NULL,
  `min_dwell` int DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `type_stat`
--

LOCK TABLES `type_stat` WRITE;
/*!40000 ALTER TABLE `type_stat` DISABLE KEYS */;
/*!40000 ALTER TABLE `type_stat` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `window`
--

DROP TABLE IF EXISTS `window`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `window` (
  `id` int NOT NULL AUTO_INCREMENT,
  `run_id` int NOT NULL,
  `special_capable` tinyint(1) NOT NULL,
  `served_general` int DEFAULT '0',
  `served_special` int DEFAULT '0',
  `borrowed_for_general` int DEFAULT '0',
  `busy_minutes` int DEFAULT '0',
  PRIMARY KEY (`id`),
  KEY `idx_run` (`run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `window`
--

LOCK TABLES `window` WRITE;
/*!40000 ALTER TABLE `window` DISABLE KEYS */;
/*!40000 ALTER TABLE `window` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Dumping routines for database 'bank_sim'
--
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-12-09 22:58:33
