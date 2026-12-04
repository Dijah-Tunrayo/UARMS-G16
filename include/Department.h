// ============================================================
// Department.h
// Represents one academic department (e.g. "Computer Science").
// A department offers many Programmes and owns many Courses.
// This header only DECLARES the class. The code is in Department.cpp.
// ============================================================
#pragma once

#include <string>
#include <vector>

#include <cppconn/resultset.h>   // sql::ResultSet: one row read from the database

#include "Programme.h"   // needed because getProgrammes() returns Programmes
#include "Course.h"      // needed because getCourses() returns Courses

class Department {
public:
    // ---------- Constructors ----------
    // Empty department (used when we fill in the fields later).
    Department();

    // New department that is not saved yet (no ID until create() runs).
    // Throws std::invalid_argument if the name is empty or too long.
    Department(const std::string& name, const std::string& description);

    // ---------- Getters ----------
    int getDepartmentId() const;                 // in your UML
    std::string getName() const;                 // ADDED: menu needs to display it
    std::string getDescription() const;          // ADDED: menu needs to display it

    // ---------- Setters (with validation) ----------
    // Throws std::invalid_argument if the name is empty or over 100 characters.
    void setName(const std::string& name);       // in your UML
    void setDescription(const std::string& description);  // ADDED: update() needs it

    // ---------- Database operations ----------
    // Saves a NEW department and stores the generated ID in this object.
    // Returns true if saved. Throws DatabaseException on failure.
    bool create();

    // Finds one department by ID. Throws std::runtime_error if not found.
    static Department findById(int id);

    // Returns one "page" of departments. page starts at 1.
    // Example: findAll(1, 10) gives the first 10 departments.
    static std::vector<Department> findAll(int page, int pageSize);

    // Saves changes to an EXISTING department. Returns true if a row changed.
    bool update();

    // Deletes this department. The database refuses if it still has
    // programmes or courses, and we turn that into an exception.
    bool remove();

    // All programmes offered by this department.
    std::vector<Programme> getProgrammes() const;

    // All courses owned by this department.
    std::vector<Course> getCourses() const;

private:
    // Builds a Department from the current row of a query result.
    // Used by findById() and findAll() so we don't repeat code.
    static Department fromResultSet(sql::ResultSet* rs);

    // ---------- Attributes (private, as in your UML) ----------
    int         departmentId_;   // 0 means "not saved yet"
    std::string name_;
    std::string description_;
};