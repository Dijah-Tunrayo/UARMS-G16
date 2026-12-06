USE uarms_db;

-- Dynamic transcript view across enrollments, courses, and grades
CREATE OR REPLACE VIEW vw_transcript AS
SELECT
    e.student_id,
    e.semester,
    c.course_code,
    c.title AS course_title,
    c.credits,
    COALESCE(g.letter_grade, 'N/A') AS letter_grade,
    CASE COALESCE(g.letter_grade, '')
        WHEN 'A' THEN 4.00
        WHEN 'B+' THEN 3.50
        WHEN 'B' THEN 3.00
        WHEN 'C+' THEN 2.50
        WHEN 'C' THEN 2.00
        WHEN 'D' THEN 1.00
        ELSE 0.00
    END AS grade_points
FROM
    enrollments e
    INNER JOIN courses c ON c.course_id = e.course_id
    LEFT JOIN grades g ON g.enrollment_id = e.enrollment_id;

-- Paginated graduating-list query pattern for large datasets (bind LIMIT ? OFFSET ?)
-- SELECT s.student_id, s.full_name,
--        COALESCE(SUM(CASE WHEN g.letter_grade <> 'F' THEN c.credits ELSE 0 END), 0) AS earned_credits,
--        COALESCE(SUM(c.credits *
--            CASE g.letter_grade
--                WHEN 'A' THEN 4.00 WHEN 'B+' THEN 3.50 WHEN 'B' THEN 3.00
--                WHEN 'C+' THEN 2.50 WHEN 'C' THEN 2.00 WHEN 'D' THEN 1.00 ELSE 0.00
--            END) / NULLIF(SUM(c.credits), 0), 0.00) AS gpa
-- FROM students s
-- JOIN enrollments e ON e.student_id = s.student_id
-- JOIN courses c ON c.course_id = e.course_id
-- LEFT JOIN grades g ON g.enrollment_id = e.enrollment_id
-- GROUP BY s.student_id, s.full_name
-- HAVING earned_credits >= 120 AND gpa >= 2.00
-- ORDER BY gpa DESC
-- LIMIT ? OFFSET ?;