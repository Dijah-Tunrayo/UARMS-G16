USE uarms;

CREATE TABLE IF NOT EXISTS roles (
    role_id     INT           NOT NULL AUTO_INCREMENT,
    role_name   VARCHAR(32)   NOT NULL,
    description VARCHAR(255)  NULL,
    PRIMARY KEY (role_id),
    UNIQUE KEY uq_roles_name (role_name)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS persons (
    person_id     INT           NOT NULL AUTO_INCREMENT,
    first_name    VARCHAR(100)  NOT NULL,
    last_name     VARCHAR(100)  NOT NULL,
    email         VARCHAR(150)  NOT NULL,
    phone         VARCHAR(30)   NULL,
    date_of_birth DATE          NULL,
    is_active     TINYINT(1)    NOT NULL DEFAULT 1,
    created_at    DATETIME      NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at    DATETIME      NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (person_id),
    UNIQUE KEY uq_persons_email (email),
    INDEX idx_persons_name (last_name, first_name),
    INDEX idx_persons_active (is_active)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS students (
    student_id     INT          NOT NULL AUTO_INCREMENT,
    person_id      INT          NOT NULL,
    student_number VARCHAR(32)  NOT NULL,
    programme_id   INT          NOT NULL,
    admission_year INT          NOT NULL,
    current_level  INT          NOT NULL DEFAULT 100,
    PRIMARY KEY (student_id),
    UNIQUE KEY uq_students_person (person_id),
    UNIQUE KEY uq_students_number (student_number),
    CONSTRAINT fk_students_person
        FOREIGN KEY (person_id) REFERENCES persons (person_id)
        ON DELETE RESTRICT ON UPDATE CASCADE,
    CONSTRAINT fk_students_programme
        FOREIGN KEY (programme_id) REFERENCES programmes (programme_id)
        ON DELETE RESTRICT ON UPDATE CASCADE,
    INDEX idx_students_programme (programme_id),
    INDEX idx_students_level (current_level)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS faculty (
    faculty_id     INT           NOT NULL AUTO_INCREMENT,
    person_id      INT           NOT NULL,
    staff_code     VARCHAR(32)   NOT NULL,
    department_id  INT           NOT NULL,
    academic_rank  VARCHAR(80)   NOT NULL DEFAULT 'Lecturer',
    specialization VARCHAR(150)  NULL,
    PRIMARY KEY (faculty_id),
    UNIQUE KEY uq_faculty_person (person_id),
    UNIQUE KEY uq_faculty_staff_code (staff_code),
    CONSTRAINT fk_faculty_person
        FOREIGN KEY (person_id) REFERENCES persons (person_id)
        ON DELETE RESTRICT ON UPDATE CASCADE,
    CONSTRAINT fk_faculty_department
        FOREIGN KEY (department_id) REFERENCES departments (department_id)
        ON DELETE RESTRICT ON UPDATE CASCADE,
    INDEX idx_faculty_department (department_id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS admins (
    admin_id        INT           NOT NULL AUTO_INCREMENT,
    person_id       INT           NOT NULL,
    admin_code      VARCHAR(32)   NOT NULL,
    office_location VARCHAR(120)  NULL,
    privilege_level INT           NOT NULL DEFAULT 1,
    PRIMARY KEY (admin_id),
    UNIQUE KEY uq_admins_person (person_id),
    UNIQUE KEY uq_admins_code (admin_code),
    CONSTRAINT fk_admins_person
        FOREIGN KEY (person_id) REFERENCES persons (person_id)
        ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS users (
    user_id       INT           NOT NULL AUTO_INCREMENT,
    person_id     INT           NOT NULL,
    role_id       INT           NOT NULL,
    username      VARCHAR(80)   NOT NULL,
    password_hash VARCHAR(255)  NOT NULL,
    password_salt VARCHAR(64)   NOT NULL DEFAULT '',
    is_active     TINYINT(1)    NOT NULL DEFAULT 1,
    last_login_at DATETIME      NULL DEFAULT NULL,
    created_at    DATETIME      NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id),
    UNIQUE KEY uq_users_person (person_id),
    UNIQUE KEY uq_users_username (username),
    CONSTRAINT fk_users_person
        FOREIGN KEY (person_id) REFERENCES persons (person_id)
        ON DELETE RESTRICT ON UPDATE CASCADE,
    CONSTRAINT fk_users_role
        FOREIGN KEY (role_id) REFERENCES roles (role_id)
        ON DELETE RESTRICT ON UPDATE CASCADE,
    INDEX idx_users_role (role_id),
    INDEX idx_users_active (is_active)
) ENGINE=InnoDB;

INSERT IGNORE INTO roles (role_id, role_name, description) VALUES
    (1, 'ADMIN',   'System administrator with full management privileges'),
    (2, 'FACULTY', 'Academic staff managing courses and assigning grades'),
    (3, 'STUDENT', 'Enrolled student viewing courses, grades, transcripts, and fees');