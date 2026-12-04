// ============================================================
// Department.cpp
// Implementation of the Department class.
// Talks to the "departments" table in the database.
// ============================================================
#include "Department.h"
#include "DatabaseConnection.h"

#include <memory>       // std::unique_ptr: cleans up statements and results
#include <stdexcept>    // std::invalid_argument, std::runtime_error, std::logic_error

#include <cppconn/prepared_statement.h>  // queries with ? placeholders
#include <cppconn/resultset.h>
#include <cppconn/exception.h>           // sql::SQLException

// A department name may not be longer than this (matches VARCHAR(100)).
static const std::size_t MAX_NAME_LENGTH = 100;

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

// Empty department. ID 0 means "not saved in the database yet".
Department::Department()
    : departmentId_(0), name_(""), description_("")
{
}

// New department. We call setName() so the validation runs
// even when the object is created.
Department::Department(const std::string& name, const std::string& description)
    : departmentId_(0), name_(""), description_(description)
{
    setName(name);   // throws std::invalid_argument if the name is bad
}

// ------------------------------------------------------------
// Getters: just return the private values.
// ------------------------------------------------------------
int Department::getDepartmentId() const          { return departmentId_; }
std::string Department::getName() const          { return name_; }
std::string Department::getDescription() const   { return description_; }

// ------------------------------------------------------------
// Setters with validation
// ------------------------------------------------------------
void Department::setName(const std::string& name)
{
    if (name.empty()) {
        throw std::invalid_argument("Department name cannot be empty.");
    }
    if (name.size() > MAX_NAME_LENGTH) {
        throw std::invalid_argument(
            "Department name cannot be longer than 100 characters.");
    }
    name_ = name;
}

void Department::setDescription(const std::string& description)
{
    description_ = description;   // any text is allowed, even empty
}

// ------------------------------------------------------------
// fromResultSet (private helper)
// Turns the CURRENT row of a query result into a Department.
// The column names must match the SQL script.
// ------------------------------------------------------------
Department Department::fromResultSet(sql::ResultSet* rs)
{
    Department d;
    d.departmentId_ = rs->getInt("department_id");
    d.name_         = rs->getString("name");
    d.description_  = rs->getString("description");
    return d;
}

// ------------------------------------------------------------
// create()
// Inserts this department as a new row and stores the new ID.
// ------------------------------------------------------------
bool Department::create()
{
    // Protect against saving the same object twice.
    if (departmentId_ != 0) {
        throw std::logic_error("This department is already saved. Use update().");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        // The ? marks are placeholders. Using them (instead of joining
        // strings) stops SQL injection attacks.
        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "INSERT INTO departments (name, description) VALUES (?, ?)"));
        stmt->setString(1, name_);
        stmt->setString(2, description_);

        if (stmt->executeUpdate() == 0) return false;

        // Ask MySQL which ID it just generated for the new row.
        std::unique_ptr<sql::PreparedStatement> idStmt(
            conn->prepareStatement("SELECT LAST_INSERT_ID() AS id"));
        std::unique_ptr<sql::ResultSet> rs(idStmt->executeQuery());
        if (rs->next()) {
            departmentId_ = rs->getInt("id");
        }
        return true;
    }
    catch (const sql::SQLException& e) {
        // 1062 = duplicate entry (the name must be unique)
        if (e.getErrorCode() == 1062) {
            throw DatabaseException(
                "A department named '" + name_ + "' already exists.");
        }
        throw DatabaseException(
            std::string("Could not create department: ") + e.what());
    }
}

// ------------------------------------------------------------
// findById() (static)
// Looks up one department. Throws if it does not exist.
// ------------------------------------------------------------
Department Department::findById(int id)
{
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT department_id, name, description "
                "FROM departments WHERE department_id = ?"));
        stmt->setInt(1, id);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

        // rs->next() moves to the first row. It is false if there are none.
        if (!rs->next()) {
            throw std::runtime_error(
                "Department with ID " + std::to_string(id) + " was not found.");
        }
        return fromResultSet(rs.get());
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not find department: ") + e.what());
    }
}

// ------------------------------------------------------------
// findAll() (static)
// Returns one page of departments, sorted by name.
// page 1 = first page. OFFSET skips the rows of earlier pages.
// ------------------------------------------------------------
std::vector<Department> Department::findAll(int page, int pageSize)
{
    if (page < 1 || pageSize < 1) {
        throw std::invalid_argument("page and pageSize must be 1 or more.");
    }

    std::vector<Department> result;
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT department_id, name, description "
                "FROM departments ORDER BY name LIMIT ? OFFSET ?"));
        stmt->setInt(1, pageSize);
        stmt->setInt(2, (page - 1) * pageSize);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {                       // loop through every row
            result.push_back(fromResultSet(rs.get()));
        }
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not list departments: ") + e.what());
    }
    return result;
}

// ------------------------------------------------------------
// update()
// Saves the current name and description of an existing department.
// ------------------------------------------------------------
bool Department::update()
{
    if (departmentId_ == 0) {
        throw std::logic_error("This department is not saved yet. Use create().");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "UPDATE departments SET name = ?, description = ? "
                "WHERE department_id = ?"));
        stmt->setString(1, name_);
        stmt->setString(2, description_);
        stmt->setInt(3, departmentId_);

        return stmt->executeUpdate() > 0;   // true if a row was changed
    }
    catch (const sql::SQLException& e) {
        if (e.getErrorCode() == 1062) {
            throw DatabaseException(
                "A department named '" + name_ + "' already exists.");
        }
        throw DatabaseException(
            std::string("Could not update department: ") + e.what());
    }
}

// ------------------------------------------------------------
// remove()
// Deletes this department. If programmes or courses still belong
// to it, MySQL refuses (foreign key error 1451). We turn that into
// a clear message.
// ------------------------------------------------------------
bool Department::remove()
{
    if (departmentId_ == 0) {
        throw std::logic_error("This department is not saved, so it cannot be removed.");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "DELETE FROM departments WHERE department_id = ?"));
        stmt->setInt(1, departmentId_);

        bool deleted = stmt->executeUpdate() > 0;
        if (deleted) departmentId_ = 0;   // it no longer exists in the database
        return deleted;
    }
    catch (const sql::SQLException& e) {
        if (e.getErrorCode() == 1451) {
            throw DatabaseException(
                "Cannot delete this department: it still has programmes or courses.");
        }
        throw DatabaseException(
            std::string("Could not delete department: ") + e.what());
    }
}

// ------------------------------------------------------------
// getProgrammes() / getCourses()
// We reuse the finders in Programme and Course so the SQL for those
// tables stays in their own classes.
// ------------------------------------------------------------
std::vector<Programme> Department::getProgrammes() const
{
    return Programme::findByDepartment(departmentId_);
}

std::vector<Course> Department::getCourses() const
{
    return Course::findByDepartment(departmentId_);
}