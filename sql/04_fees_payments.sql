CREATE DATABASE IF NOT EXISTS uarms_db CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;

USE uarms_db;

CREATE TABLE IF NOT EXISTS graduation_rules (
    rule_id INT AUTO_INCREMENT PRIMARY KEY,
    degree_class VARCHAR(60) NOT NULL UNIQUE,
    min_gpa DECIMAL(4, 2) NOT NULL,
    max_gpa DECIMAL(4, 2) NOT NULL,
    min_credits INT NOT NULL DEFAULT 120,
    max_balance DECIMAL(12, 2) NOT NULL DEFAULT 0.00
);

INSERT IGNORE INTO
    graduation_rules (
        degree_class,
        min_gpa,
        max_gpa,
        min_credits,
        max_balance
    )
VALUES (
        'First Class',
        3.60,
        4.00,
        120,
        0.00
    ),
    (
        'Second Class Upper',
        3.00,
        3.59,
        120,
        0.00
    ),
    (
        'Second Class Lower',
        2.50,
        2.99,
        120,
        0.00
    ),
    ('Pass', 2.00, 2.49, 120, 0.00);

CREATE TABLE IF NOT EXISTS fees (
    fee_id INT AUTO_INCREMENT PRIMARY KEY,
    student_id INT NOT NULL,
    semester VARCHAR(30) NOT NULL,
    description VARCHAR(150) NOT NULL,
    amount_due DECIMAL(12, 2) NOT NULL CHECK (amount_due >= 0),
    amount_paid DECIMAL(12, 2) NOT NULL DEFAULT 0.00 CHECK (amount_paid >= 0),
    status VARCHAR(20) NOT NULL DEFAULT 'UNPAID',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_fees_student_sem (student_id, semester)
);

CREATE TABLE IF NOT EXISTS payments (
    payment_id INT AUTO_INCREMENT PRIMARY KEY,
    fee_id INT NOT NULL,
    student_id INT NOT NULL,
    amount DECIMAL(12, 2) NOT NULL CHECK (amount > 0),
    payment_method VARCHAR(30) NOT NULL DEFAULT 'BANK_TRANSFER',
    reference_code VARCHAR(60) NOT NULL UNIQUE,
    paid_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_payments_fee (fee_id),
    INDEX idx_payments_student (student_id),
    CONSTRAINT fk_payments_fee FOREIGN KEY (fee_id) REFERENCES fees (fee_id) ON DELETE RESTRICT ON UPDATE CASCADE
);