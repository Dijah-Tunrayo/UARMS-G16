// ============================================================
// Course.h
// Represents one course (e.g. "CS101 - Introduction to Programming").
// Every course belongs to exactly one Department.
// Students register for courses through the Enrollment class.
// This header only DECLARES the class. The code is in Course.cpp.
// ============================================================
#pragma once

#include <string>
#include <vector>

#include <cppconn/resultset.h>   // sql::ResultSet: one row read from the database

class Course {
public:
    // ---------- Constructors ----------
    // Empty course (fields are filled in later, e.g. from the database).
    Course();

    // New course that is not saved yet (no ID until create() runs).
    // New courses start as ACTIVE.
    // Throws std::invalid_argument if any value is invalid.
    Course(int departmentId,
           const std::string& courseCode,
           const std::string& title,
           const std::string& description,
           int credits);

    // ---------- Getters ----------
    int getCourseId() const;                  // in your UML
    int getDepartmentId() const;              // ADDED: menu needs it
    std::string getCourseCode() const;        // ADDED: menu needs to display it
    std::string getTitle() const;             // ADDED: menu needs to display it
    std::string getDescription() const;       // ADDED: menu needs to display it
    int getCredits() const;                   // ADDED: menu needs to display it
    bool getIsActive() const;                 // ADDED: enrolling must check it

    // ---------- Setters (with validation) ----------
    // Credits must be between 1 and 6. Throws std::invalid_argument otherwise.
    void setCredits(int credits);                       // in your UML

    // Course code must look like "CS101": 2 to 4 capital letters followed
    // by 3 digits. Throws std::invalid_argument otherwise.
    void setCourseCode(const std::string& code);        // in your UML

    // Title must not be empty or over 150 characters.
    void setTitle(const std::string& title);            // ADDED: update needs it

    void setDescription(const std::string& description);  // ADDED: update needs it

    // Must be a positive ID. Throws std::invalid_argument otherwise.
    void setDepartmentId(int departmentId);             // ADDED: update needs it

    // ---------- Database operations ----------
    // Saves a NEW course and stores the generated ID in this object.
    // Throws DatabaseException on failure (e.g. duplicate course code).
    bool create();

    // Finds one course by ID. Throws std::runtime_error if not found.
    static Course findById(int id);

    // Finds one course by its code (e.g. "CS101"). Throws if not found.
    static Course findByCode(const std::string& code);

    // Returns one "page" of courses. page starts at 1.
    static std::vector<Course> findAll(int page, int pageSize);

    // All courses owned by one department (used by Department).
    static std::vector<Course> findByDepartment(int departmentId);

    // True if at least one student is enrolled in this course.
    bool hasEnrollments() const;

    // Deletes this course. REFUSED if it has enrollments, so academic
    // history is kept. Deactivate it instead.
    bool remove();

    // Makes the course available for registration again.
    bool activate();

    // Stops new registrations but keeps all existing records.
    bool deactivate();

private:
    // Builds a Course from the current row of a query result.
    static Course fromResultSet(sql::ResultSet* rs);

    // Shared by activate() and deactivate(): sets is_active in the database.
    bool setActive(bool active);

    // ---------- Attributes (private, as in your UML) ----------
    int         courseId_;       // 0 means "not saved yet"
    int         departmentId_;   // which department owns it
    std::string courseCode_;
    std::string title_;
    std::string description_;
    int         credits_;
    bool        isActive_;       // false = no new registrations allowed
};