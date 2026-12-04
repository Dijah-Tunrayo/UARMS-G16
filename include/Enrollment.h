// ============================================================
// Enrollment.h
// Represents ONE student registered for ONE course in ONE semester.
// It is the "junction" class that links Student and Course, which is
// how the many-to-many relationship is modelled.
// This header only DECLARES the class. The code is in Enrollment.cpp.
// ============================================================
#pragma once

#include <string>
#include <vector>

#include <cppconn/resultset.h>   // sql::ResultSet: one row read from the database

class Enrollment {
public:
    // ---------- Constructors ----------
    // Empty enrollment (fields are filled in later, e.g. from the database).
    Enrollment();

    // New enrollment that is not saved yet (no ID until enroll() runs).
    // The status starts as "enrolled" and the date is set by enroll().
    // Throws std::invalid_argument if any value is invalid.
    Enrollment(int studentId, int courseId, const std::string& semester);

    // ---------- Getters ----------
    int getEnrollmentId() const;                 // in your UML
    int getStudentId() const;                    // ADDED: Grade and the menu need it
    int getCourseId() const;                     // ADDED: menu needs it
    std::string getSemester() const;             // ADDED: menu needs to display it
    std::string getEnrollmentDate() const;       // ADDED: stored as text "YYYY-MM-DD"
    std::string getStatus() const;               // ADDED: "enrolled", "dropped" or "completed"

    // ---------- Setters (with validation) ----------
    // Semester must not be empty or over 20 characters (e.g. "2025-S1").
    // Throws std::invalid_argument otherwise.
    void setSemester(const std::string& semester);   // in your UML

    // ---------- Workflow 1: a student registers for a course ----------
    // Does the whole registration:
    //   1. checks the course exists and is active,
    //   2. checks the student is not already enrolled that semester,
    //   3. inserts the enrollment with status "enrolled" and today's date.
    // Returns true if saved. Throws DatabaseException if a check fails.
    bool enroll();

    // True if this student is already registered for this course in this
    // semester (and has not dropped it).
    bool isDuplicate() const;

    // ---------- Finders ----------
    // Finds one enrollment by ID. Throws std::runtime_error if not found.
    static Enrollment findById(int id);

    // All enrollments of one student in one semester.
    static std::vector<Enrollment> findByStudent(int studentId,
                                                 const std::string& semester);

    // One page of enrollments for one course. page starts at 1.
    static std::vector<Enrollment> findByCourse(int courseId,
                                                int page,
                                                int pageSize);

    // ---------- Changing an enrollment ----------
    // Changes the status. Allowed: "enrolled", "dropped", "completed".
    // Throws std::invalid_argument for any other value.
    bool updateStatus(const std::string& status);

    // The student drops the course. The record is KEPT (status "dropped").
    bool drop();

    // Deletes the record. Refused if a grade exists for it.
    bool remove();

private:
    // Builds an Enrollment from the current row of a query result.
    static Enrollment fromResultSet(sql::ResultSet* rs);

    // ---------- Attributes (private, as in your UML) ----------
    int         enrollmentId_;     // 0 means "not saved yet"
    int         studentId_;
    int         courseId_;
    std::string semester_;
    std::string enrollmentDate_;   // "YYYY-MM-DD", empty until saved
    std::string status_;           // "enrolled", "dropped" or "completed"
};