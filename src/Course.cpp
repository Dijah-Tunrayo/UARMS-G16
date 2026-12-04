// ============================================================
// Course.cpp
// Implementation of the Course class.
// Talks to the "courses" table (and reads "enrollments" to check
// whether anyone is registered).
// ============================================================
#include "Course.h"
#include "DatabaseConnection.h"

#include <cctype>       // std::isupper, std::isdigit: character checks
#include <memory>       // std::unique_ptr: cleans up statements and results
#include <stdexcept>    // std::invalid_argument, std::runtime_error, std::logic_error

#include <cppconn/prepared_statement.h>  // queries with ? placeholders
#include <cppconn/resultset.h>
#include <cppconn/exception.h>           // sql::SQLException

// ------------------------------------------------------------
// Validation rules (kept in one place so they are easy to change)
// ------------------------------------------------------------
static const std::size_t MAX_TITLE_LENGTH = 150;
static const int MIN_CREDITS = 1;
static const int MAX_CREDITS = 6;

// ------------------------------------------------------------
// Helper (only used inside this file): checks a course code looks
// like "CS101": 2 to 4 capital letters followed by exactly 3 digits.
// ------------------------------------------------------------
static bool isValidCourseCode(const std::string& code)
{
    // Count the capital letters at the start.
    std::size_t i = 0;
    while (i < code.size() && std::isupper(static_cast<unsigned char>(code[i]))) {
        ++i;
    }
    if (i < 2 || i > 4) return false;           // need 2 to 4 letters

    // The rest must be exactly 3 digits.
    if (code.size() - i != 3) return false;
    for (; i < code.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(code[i]))) return false;
    }
    return true;
}

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

// Empty course. ID 0 means "not saved in the database yet".
Course::Course()
    : courseId_(0), departmentId_(0), courseCode_(""), title_(""),
      description_(""), credits_(0), isActive_(true)
{
}

// New course. We call the setters so validation runs on creation.
// New courses start active.
Course::Course(int departmentId,
               const std::string& courseCode,
               const std::string& title,
               const std::string& description,
               int credits)
    : courseId_(0), departmentId_(0), courseCode_(""), title_(""),
      description_(description), credits_(0), isActive_(true)
{
    setDepartmentId(departmentId);
    setCourseCode(courseCode);
    setTitle(title);
    setCredits(credits);
}

// ------------------------------------------------------------
// Getters: just return the private values.
// ------------------------------------------------------------
int Course::getCourseId() const              { return courseId_; }
int Course::getDepartmentId() const          { return departmentId_; }
std::string Course::getCourseCode() const    { return courseCode_; }
std::string Course::getTitle() const         { return title_; }
std::string Course::getDescription() const   { return description_; }
int Course::getCredits() const               { return credits_; }
bool Course::getIsActive() const             { return isActive_; }

// ------------------------------------------------------------
// Setters with validation
// ------------------------------------------------------------
void Course::setDepartmentId(int departmentId)
{
    if (departmentId <= 0) {
        throw std::invalid_argument("Department ID must be a positive number.");
    }
    departmentId_ = departmentId;
}

void Course::setCourseCode(const std::string& code)
{
    if (!isValidCourseCode(code)) {
        throw std::invalid_argument(
            "Invalid course code. Use 2 to 4 capital letters followed by "
            "3 digits, e.g. CS101.");
    }
    courseCode_ = code;
}

void Course::setTitle(const std::string& title)
{
    if (title.empty()) {
        throw std::invalid_argument("Course title cannot be empty.");
    }
    if (title.size() > MAX_TITLE_LENGTH) {
        throw std::invalid_argument(
            "Course title cannot be longer than 150 characters.");
    }
    title_ = title;
}

void Course::setDescription(const std::string& description)
{
    description_ = description;   // any text is allowed, even empty
}

void Course::setCredits(int credits)
{
    if (credits < MIN_CREDITS || credits > MAX_CREDITS) {
        throw std::invalid_argument("Credits must be between 1 and 6.");
    }
    credits_ = credits;
}

// ------------------------------------------------------------
// fromResultSet (private helper)
// Turns the CURRENT row of a query result into a Course.
// ------------------------------------------------------------
Course Course::fromResultSet(sql::ResultSet* rs)
{
    Course c;
    c.courseId_     = rs->getInt("course_id");
    c.departmentId_ = rs->getInt("department_id");
    c.courseCode_   = rs->getString("course_code");
    c.title_        = rs->getString("title");
    c.description_  = rs->getString("description");
    c.credits_      = rs->getInt("credits");
    c.isActive_     = rs->getBoolean("is_active");
    return c;
}

// The column list is the same in every SELECT, so we keep it in one place.
static const char* COURSE_COLUMNS =
    "course_id, department_id, course_code, title, description, credits, is_active";

// ------------------------------------------------------------
// create()
// Inserts this course as a new row and stores the new ID.
// ------------------------------------------------------------
bool Course::create()
{
    if (courseId_ != 0) {
        throw std::logic_error("This course is already saved. Use the update methods.");
    }
    if (departmentId_ == 0 || courseCode_.empty() || title_.empty() || credits_ == 0) {
        throw std::logic_error("Course is incomplete. Fill in all fields first.");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "INSERT INTO courses "
                "(department_id, course_code, title, description, credits, is_active) "
                "VALUES (?, ?, ?, ?, ?, ?)"));
        stmt->setInt(1, departmentId_);
        stmt->setString(2, courseCode_);
        stmt->setString(3, title_);
        stmt->setString(4, description_);
        stmt->setInt(5, credits_);
        stmt->setBoolean(6, isActive_);

        if (stmt->executeUpdate() == 0) return false;

        std::unique_ptr<sql::PreparedStatement> idStmt(
            conn->prepareStatement("SELECT LAST_INSERT_ID() AS id"));
        std::unique_ptr<sql::ResultSet> rs(idStmt->executeQuery());
        if (rs->next()) {
            courseId_ = rs->getInt("id");
        }
        return true;
    }
    catch (const sql::SQLException& e) {
        if (e.getErrorCode() == 1062) {          // duplicate course code
            throw DatabaseException(
                "A course with code '" + courseCode_ + "' already exists.");
        }
        if (e.getErrorCode() == 1452) {          // department does not exist
            throw DatabaseException(
                "Cannot create course: department "
                + std::to_string(departmentId_) + " does not exist.");
        }
        throw DatabaseException(
            std::string("Could not create course: ") + e.what());
    }
}

// ------------------------------------------------------------
// findById() (static)
// ------------------------------------------------------------
Course Course::findById(int id)
{
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                std::string("SELECT ") + COURSE_COLUMNS +
                " FROM courses WHERE course_id = ?"));
        stmt->setInt(1, id);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) {
            throw std::runtime_error(
                "Course with ID " + std::to_string(id) + " was not found.");
        }
        return fromResultSet(rs.get());
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not find course: ") + e.what());
    }
}

// ------------------------------------------------------------
// findByCode() (static)
// ------------------------------------------------------------
Course Course::findByCode(const std::string& code)
{
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                std::string("SELECT ") + COURSE_COLUMNS +
                " FROM courses WHERE course_code = ?"));
        stmt->setString(1, code);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) {
            throw std::runtime_error(
                "Course with code '" + code + "' was not found.");
        }
        return fromResultSet(rs.get());
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not find course: ") + e.what());
    }
}

// ------------------------------------------------------------
// findAll() (static)
// One page of courses, sorted by code.
// ------------------------------------------------------------
std::vector<Course> Course::findAll(int page, int pageSize)
{
    if (page < 1 || pageSize < 1) {
        throw std::invalid_argument("page and pageSize must be 1 or more.");
    }

    std::vector<Course> result;
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                std::string("SELECT ") + COURSE_COLUMNS +
                " FROM courses ORDER BY course_code LIMIT ? OFFSET ?"));
        stmt->setInt(1, pageSize);
        stmt->setInt(2, (page - 1) * pageSize);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {
            result.push_back(fromResultSet(rs.get()));
        }
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not list courses: ") + e.what());
    }
    return result;
}

// ------------------------------------------------------------
// findByDepartment() (static)
// Department::getCourses() calls this.
// ------------------------------------------------------------
std::vector<Course> Course::findByDepartment(int departmentId)
{
    std::vector<Course> result;
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                std::string("SELECT ") + COURSE_COLUMNS +
                " FROM courses WHERE department_id = ? ORDER BY course_code"));
        stmt->setInt(1, departmentId);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {
            result.push_back(fromResultSet(rs.get()));
        }
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not list courses: ") + e.what());
    }
    return result;
}

// ------------------------------------------------------------
// hasEnrollments()
// Counts the enrollments for this course. True if there is any.
// ------------------------------------------------------------
bool Course::hasEnrollments() const
{
    if (courseId_ == 0) return false;   // not saved, so nobody can be enrolled

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT COUNT(*) AS total FROM enrollments WHERE course_id = ?"));
        stmt->setInt(1, courseId_);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        return rs->next() && rs->getInt("total") > 0;
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not check enrollments: ") + e.what());
    }
}

// ------------------------------------------------------------
// remove()
// Deletes the course ONLY if nobody is enrolled. Otherwise we refuse
// so academic history is kept (use deactivate() instead).
// ------------------------------------------------------------
bool Course::remove()
{
    if (courseId_ == 0) {
        throw std::logic_error("This course is not saved, so it cannot be removed.");
    }
    if (hasEnrollments()) {
        throw DatabaseException(
            "Cannot delete a course that has enrollments. Deactivate it instead.");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement("DELETE FROM courses WHERE course_id = ?"));
        stmt->setInt(1, courseId_);

        bool deleted = stmt->executeUpdate() > 0;
        if (deleted) courseId_ = 0;
        return deleted;
    }
    catch (const sql::SQLException& e) {
        if (e.getErrorCode() == 1451) {   // an enrollment appeared in the meantime
            throw DatabaseException(
                "Cannot delete a course that has enrollments. Deactivate it instead.");
        }
        throw DatabaseException(
            std::string("Could not delete course: ") + e.what());
    }
}

// ------------------------------------------------------------
// setActive() (private helper), activate(), deactivate()
// ------------------------------------------------------------
bool Course::setActive(bool active)
{
    if (courseId_ == 0) {
        throw std::logic_error("This course is not saved yet. Use create().");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "UPDATE courses SET is_active = ? WHERE course_id = ?"));
        stmt->setBoolean(1, active);
        stmt->setInt(2, courseId_);

        stmt->executeUpdate();
        isActive_ = active;    // keep the object in step with the database
        return true;
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not change course status: ") + e.what());
    }
}

bool Course::activate()   { return setActive(true); }
bool Course::deactivate() { return setActive(false); }