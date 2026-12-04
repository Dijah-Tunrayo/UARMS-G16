-- ============================================================
-- 03_courses_enrollment_grades.sql
-- Creates "courses", "enrollments" and "grades".
-- Run AFTER 00 and 02 (it needs "departments").
-- The column names match the C++ classes Course, Enrollment, Grade.
-- ============================================================

USE uarms;

-- ------------------------------------------------------------
-- courses
-- One row per course, e.g. CS101 - Introduction to Programming.
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS courses (
    course_id      INT           NOT NULL AUTO_INCREMENT,
    department_id  INT           NOT NULL,
    course_code    VARCHAR(10)   NOT NULL,
    title          VARCHAR(150)  NOT NULL,
    description    TEXT          NOT NULL,
    credits        INT           NOT NULL,
    -- is_active: 1 = students can register, 0 = deactivated.
    -- Course::deactivate() sets this to 0 instead of deleting the row.
    is_active      TINYINT(1)    NOT NULL DEFAULT 1,

    PRIMARY KEY (course_id),

    -- No two courses share a code (Course::create() turns the
    -- duplicate error 1062 into a message).
    UNIQUE KEY uq_courses_code (course_code),

    -- Same range as Course::setCredits().
    CONSTRAINT chk_courses_credits CHECK (credits BETWEEN 1 AND 6),

    -- The department must exist. RESTRICT: a department that still
    -- owns courses cannot be deleted.
    CONSTRAINT fk_courses_department
        FOREIGN KEY (department_id) REFERENCES departments (department_id)
        ON DELETE RESTRICT
        ON UPDATE CASCADE
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- enrollments
-- One row = one student registered for one course in one semester.
-- This is the "junction" table behind the Student-Course many-to-many.
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS enrollments (
    enrollment_id    INT          NOT NULL AUTO_INCREMENT,
    student_id       INT          NOT NULL,   -- A's students table (see link at the bottom)
    course_id        INT          NOT NULL,
    semester         VARCHAR(20)  NOT NULL,   -- e.g. '2026-S1'
    enrollment_date  DATE         NOT NULL,
    status           VARCHAR(20)  NOT NULL DEFAULT 'enrolled',

    PRIMARY KEY (enrollment_id),

    -- A student can register for a course only ONCE per semester.
    -- Enrollment::enroll() depends on this rule.
    UNIQUE KEY uq_enrollment (student_id, course_id, semester),

    -- Same statuses as Enrollment::updateStatus().
    CONSTRAINT chk_enrollments_status CHECK
        (status IN ('enrolled', 'dropped', 'completed')),

    -- RESTRICT: a course that has enrollments cannot be deleted, so
    -- academic history is kept (Course::remove() reports error 1451).
    CONSTRAINT fk_enrollments_course
        FOREIGN KEY (course_id) REFERENCES courses (course_id)
        ON DELETE RESTRICT
        ON UPDATE CASCADE
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- grades
-- At most ONE grade per enrollment.
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS grades (
    grade_id       INT            NOT NULL AUTO_INCREMENT,
    enrollment_id  INT            NOT NULL,
    score          DECIMAL(5,2)   NOT NULL,
    letter_grade   VARCHAR(2)     NOT NULL,
    graded_by      INT            NOT NULL,   -- A's users table (see link at the bottom)
    graded_at      DATETIME       NOT NULL DEFAULT CURRENT_TIMESTAMP,

    PRIMARY KEY (grade_id),

    -- UNIQUE on enrollment_id = one grade per enrollment. Grade::assign()
    -- turns the duplicate error 1062 into "use update() instead".
    UNIQUE KEY uq_grades_enrollment (enrollment_id),

    -- Same range as Grade::setScore().
    CONSTRAINT chk_grades_score CHECK (score BETWEEN 0 AND 100),

    -- A grade cannot exist without its enrollment, and an enrollment
    -- that has a grade cannot be deleted (Enrollment::remove()).
    CONSTRAINT fk_grades_enrollment
        FOREIGN KEY (enrollment_id) REFERENCES enrollments (enrollment_id)
        ON DELETE RESTRICT
        ON UPDATE CASCADE
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- Sample courses for testing (safe to run twice).
-- ------------------------------------------------------------
INSERT IGNORE INTO courses
    (department_id, course_code, title, description, credits, is_active)
SELECT department_id, 'CS101', 'Introduction to Programming',
       'Basic programming concepts in C++.', 3, 1
FROM departments WHERE name = 'Computer Science';

INSERT IGNORE INTO courses
    (department_id, course_code, title, description, credits, is_active)
SELECT department_id, 'CS201', 'Data Structures',
       'Lists, trees, graphs and their algorithms.', 3, 1
FROM departments WHERE name = 'Computer Science';

INSERT IGNORE INTO courses
    (department_id, course_code, title, description, credits, is_active)
SELECT department_id, 'BA101', 'Principles of Management',
       'Introduction to organisations and management.', 3, 1
FROM departments WHERE name = 'Business Administration';

-- ============================================================
-- LINKS TO A's TABLES  (enable once 01_users.sql has been run)
-- ------------------------------------------------------------
-- These two links are commented out because A's tables do not exist
-- yet. The names below are ASSUMPTIONS: A must confirm that the tables
-- are called "students" and "users" and that their ID columns are
-- "student_id" and "user_id". Change the names if they differ, remove
-- the leading "-- " from the lines, and run them ONCE.
-- ============================================================
-- ALTER TABLE enrollments
--     ADD CONSTRAINT fk_enrollments_student
--     FOREIGN KEY (student_id) REFERENCES students (student_id)
--     ON DELETE RESTRICT ON UPDATE CASCADE;
--
-- ALTER TABLE grades
--     ADD CONSTRAINT fk_grades_graded_by
--     FOREIGN KEY (graded_by) REFERENCES users (user_id)
--     ON DELETE RESTRICT ON UPDATE CASCADE;