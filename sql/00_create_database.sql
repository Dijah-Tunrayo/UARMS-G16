-- ============================================================
-- 00_create_database.sql
-- Creates the UARMS database. Run this FIRST, before every
-- other script (01, 02, 03, 04).
-- ============================================================

-- Creates the database only if it does not exist yet, so running
-- this script twice does not cause an error.
-- utf8mb4 lets the database store any character (accents, etc.).
CREATE DATABASE IF NOT EXISTS uarms
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

-- Every table created by the scripts after this one goes into "uarms".
USE uarms;

-- ------------------------------------------------------------
-- OPTIONAL: start again from nothing (deletes ALL data!).
-- Only un-comment these two lines when you really want to wipe
-- the database and rebuild it.
-- ------------------------------------------------------------
-- DROP DATABASE IF EXISTS uarms;
-- CREATE DATABASE uarms CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;

-- ------------------------------------------------------------
-- NOTE: the C++ program reads its login from environment variables
-- UARMS_DB_USER and UARMS_DB_PASSWORD. Do NOT write a password in
-- this file, because it is pushed to GitHub. Create the MySQL user
-- by hand in Workbench instead, or use "root" while developing.
-- ------------------------------------------------------------