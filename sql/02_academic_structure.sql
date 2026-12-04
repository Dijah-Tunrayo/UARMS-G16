-- ============================================================
-- 02_academic_structure.sql
-- Creates the "departments" and "programmes" tables.
-- Run AFTER 00_create_database.sql.
-- The column names match the C++ classes Department and Programme.
-- ============================================================

USE uarms;

-- ------------------------------------------------------------
-- departments
-- One row per academic department, e.g. "Computer Science".
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS departments (
    -- AUTO_INCREMENT: MySQL picks the next ID itself.
    -- The C++ code reads it back with LAST_INSERT_ID().
    department_id  INT           NOT NULL AUTO_INCREMENT,
    name           VARCHAR(100)  NOT NULL,
    description    TEXT          NOT NULL,

    PRIMARY KEY (department_id),

    -- Two departments cannot share a name. The C++ code catches the
    -- duplicate error (1062) and shows a friendly message.
    UNIQUE KEY uq_departments_name (name)
) ENGINE=InnoDB;   -- InnoDB is required for foreign keys

-- ------------------------------------------------------------
-- programmes
-- One row per degree programme, e.g. "BSc Computer Science".
-- Every programme belongs to exactly one department.
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS programmes (
    programme_id    INT           NOT NULL AUTO_INCREMENT,
    department_id   INT           NOT NULL,
    name            VARCHAR(100)  NOT NULL,
    degree_type     VARCHAR(20)   NOT NULL,
    duration_years  INT           NOT NULL,

    PRIMARY KEY (programme_id),

    -- A department cannot offer two programmes with the same name.
    UNIQUE KEY uq_programmes_dept_name (department_id, name),

    -- Same rules as Programme::setDegreeType / setDurationYears,
    -- so bad data is refused even if someone bypasses the C++ code.
    CONSTRAINT chk_programmes_degree CHECK
        (degree_type IN ('BSc','BA','MSc','MA','PhD','Diploma','Certificate')),
    CONSTRAINT chk_programmes_duration CHECK
        (duration_years BETWEEN 1 AND 8),

    -- FOREIGN KEY: department_id must exist in departments.
    -- RESTRICT: a department that still has programmes cannot be deleted.
    -- (MySQL error 1451, which Department::remove() turns into a message.)
    CONSTRAINT fk_programmes_department
        FOREIGN KEY (department_id) REFERENCES departments (department_id)
        ON DELETE RESTRICT
        ON UPDATE CASCADE
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- Sample data for testing (safe to run twice: INSERT IGNORE skips
-- rows that already exist because of the UNIQUE keys above).
-- ------------------------------------------------------------
INSERT IGNORE INTO departments (name, description) VALUES
    ('Computer Science', 'Computing, software and systems.'),
    ('Business Administration', 'Management, finance and entrepreneurship.');

INSERT IGNORE INTO programmes (department_id, name, degree_type, duration_years)
SELECT department_id, 'BSc Computer Science', 'BSc', 4
FROM departments WHERE name = 'Computer Science';

INSERT IGNORE INTO programmes (department_id, name, degree_type, duration_years)
SELECT department_id, 'MSc Computer Science', 'MSc', 2
FROM departments WHERE name = 'Computer Science';

INSERT IGNORE INTO programmes (department_id, name, degree_type, duration_years)
SELECT department_id, 'BSc Business Administration', 'BSc', 4
FROM departments WHERE name = 'Business Administration';