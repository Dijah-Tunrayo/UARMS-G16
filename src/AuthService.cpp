#include "AuthService.h"
#include "Admin.h"
#include "DatabaseConnection.h"
#include "Faculty.h"
#include "Student.h"

#include <cppconn/connection.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/sqlstring.h>

#include <functional>
#include <memory>
#include <stdexcept>
#include <string>

namespace uarms
{

    AuthService::AuthService()
        : currentRole_(Role::Guest),
          currentPersonId_(0),
          currentUserId_(0),
          currentUsername_(""),
          currentPerson_(nullptr) {}

    DatabaseConnection &AuthService::db() const
    {
        return DatabaseConnection::getInstance();
    }

    int AuthService::getRoleIdFor(Role role)
    {
        switch (role)
        {
        case Role::Admin:
            return 1;
        case Role::Faculty:
            return 2;
        case Role::Student:
            return 3;
        default:
            throw std::invalid_argument("Cannot assign database role_id for Guest.");
        }
    }

    std::string AuthService::hashPassword(const std::string &plainPassword)
    {
        std::size_t hashedValue = std::hash<std::string>{}(plainPassword);
        return std::to_string(hashedValue);
    }

    bool AuthService::verifyPassword(const std::string &plainPassword,
                                     const std::string &storedHash)
    {
        return hashPassword(plainPassword) == storedHash;
    }

    bool AuthService::login(const std::string &username, const std::string &plainPassword)
    {
        if (username.empty() || plainPassword.empty())
        {
            return false;
        }

        try
        {
            sql::Connection *conn = db().getConnection();
            std::unique_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(
                "SELECT u.user_id, u.person_id, u.username, u.password_hash, u.is_active AS user_active, "
                "       r.role_name, "
                "       p.first_name, p.last_name, p.email, p.phone, "
                "       DATE_FORMAT(p.date_of_birth, '%Y-%m-%d') AS dob, p.is_active AS person_active, "
                "       s.student_number, s.programme_id, s.admission_year, s.current_level, "
                "       f.staff_code, f.department_id, f.academic_rank, f.specialization, "
                "       a.admin_code, a.office_location, a.privilege_level "
                "FROM users u "
                "JOIN roles r ON u.role_id = r.role_id "
                "JOIN persons p ON u.person_id = p.person_id "
                "LEFT JOIN students s ON p.person_id = s.person_id "
                "LEFT JOIN faculty f ON p.person_id = f.person_id "
                "LEFT JOIN admins a ON p.person_id = a.person_id "
                "WHERE u.username = ? LIMIT 1"));

            stmt->setString(1, username);
            std::unique_ptr<sql::ResultSet> res(stmt->executeQuery());

            if (!res->next())
            {
                return false;
            }

            bool userActive = res->getBoolean("user_active");
            bool personActive = res->getBoolean("person_active");
            std::string storedHash = res->getString("password_hash");

            if (!userActive || !personActive || !verifyPassword(plainPassword, storedHash))
            {
                return false;
            }

            int userId = res->getInt("user_id");
            int personId = res->getInt("person_id");
            std::string dbUsername = res->getString("username");
            Role role = stringToRole(res->getString("role_name"));

            std::string firstName = res->getString("first_name");
            std::string lastName = res->getString("last_name");
            std::string email = res->getString("email");
            std::string phone = res->isNull("phone") ? "" : res->getString("phone");
            std::string dob = res->isNull("dob") ? "" : res->getString("dob");

            std::unique_ptr<Person> loadedPerson;
            if (role == Role::Student)
            {
                loadedPerson = std::make_unique<Student>(
                    personId, firstName, lastName, email,
                    res->isNull("student_number") ? "" : res->getString("student_number"),
                    res->isNull("programme_id") ? 1 : res->getInt("programme_id"),
                    res->isNull("admission_year") ? 2026 : res->getInt("admission_year"),
                    res->isNull("current_level") ? 100 : res->getInt("current_level"),
                    phone, dob, personActive);
            }
            else if (role == Role::Faculty)
            {
                loadedPerson = std::make_unique<Faculty>(
                    personId, firstName, lastName, email,
                    res->isNull("staff_code") ? "" : res->getString("staff_code"),
                    res->isNull("department_id") ? 1 : res->getInt("department_id"),
                    res->isNull("academic_rank") ? "Lecturer" : res->getString("academic_rank"),
                    res->isNull("specialization") ? "" : res->getString("specialization"),
                    phone, dob, personActive);
            }
            else if (role == Role::Admin)
            {
                loadedPerson = std::make_unique<Admin>(
                    personId, firstName, lastName, email,
                    res->isNull("admin_code") ? "" : res->getString("admin_code"),
                    res->isNull("office_location") ? "" : res->getString("office_location"),
                    res->isNull("privilege_level") ? 1 : res->getInt("privilege_level"),
                    phone, dob, personActive);
            }

            if (!loadedPerson)
            {
                return false;
            }

            std::unique_ptr<sql::PreparedStatement> loginUpdate(conn->prepareStatement(
                "UPDATE users SET last_login_at = CURRENT_TIMESTAMP WHERE user_id = ?"));
            loginUpdate->setInt(1, userId);
            loginUpdate->executeUpdate();

            currentUserId_ = userId;
            currentPersonId_ = personId;
            currentUsername_ = dbUsername;
            currentRole_ = role;
            currentPerson_ = std::move(loadedPerson);
            return true;
        }
        catch (const sql::SQLException &e)
        {
            throw DatabaseException("Login query failed: " + std::string(e.what()));
        }
    }

    void AuthService::logout()
    {
        currentRole_ = Role::Guest;
        currentPersonId_ = 0;
        currentUserId_ = 0;
        currentUsername_.clear();
        currentPerson_.reset();
    }

    bool AuthService::isLoggedIn() const
    {
        return currentRole_ != Role::Guest && currentPersonId_ > 0 && currentPerson_ != nullptr;
    }

    Role AuthService::getCurrentRole() const { return currentRole_; }
    int AuthService::getCurrentPersonId() const { return currentPersonId_; }
    int AuthService::getCurrentUserId() const { return currentUserId_; }
    const std::string &AuthService::getCurrentUsername() const { return currentUsername_; }
    const Person *AuthService::getCurrentPerson() const { return currentPerson_.get(); }

    bool AuthService::roleAllows(Role role, Permission permission)
    {
        if (role == Role::Admin)
        {
            return true;
        }

        if (role == Role::Faculty)
        {
            return permission == Permission::ManageCourses ||
                   permission == Permission::AssignOrModifyGrades ||
                   permission == Permission::ViewAllTranscripts;
        }

        if (role == Role::Student)
        {
            return permission == Permission::EnrollInCourses ||
                   permission == Permission::ViewOwnTranscript;
        }

        return false;
    }

    bool AuthService::can(Permission permission) const
    {
        if (!isLoggedIn())
        {
            return false;
        }
        return roleAllows(currentRole_, permission);
    }

    void AuthService::requirePermission(Permission permission) const
    {
        if (!isLoggedIn())
        {
            throw std::runtime_error("Please log in first.");
        }
        if (!can(permission))
        {
            throw std::runtime_error("Access denied for role: " + roleToString(currentRole_));
        }
    }

    bool AuthService::createPersonAccount(Person &person,
                                          const std::string &username,
                                          const std::string &plainPassword)
    {
        requirePermission(Permission::ManageUsers);
        if (username.empty() || plainPassword.empty())
        {
            return false;
        }

        bool startedTx = false;
        try
        {
            sql::Connection *conn = db().getConnection();
            db().beginTransaction();
            startedTx = true;

            std::unique_ptr<sql::PreparedStatement> personStmt(conn->prepareStatement(
                "INSERT INTO persons (first_name, last_name, email, phone, date_of_birth, is_active) "
                "VALUES (?, ?, ?, NULLIF(?, ''), NULLIF(?, ''), ?)"));
            personStmt->setString(1, person.getFirstName());
            personStmt->setString(2, person.getLastName());
            personStmt->setString(3, person.getEmail());
            personStmt->setString(4, person.getPhone());
            personStmt->setString(5, person.getDateOfBirth());
            personStmt->setBoolean(6, person.getIsActive());
            personStmt->executeUpdate();

            std::unique_ptr<sql::PreparedStatement> idStmt(
                conn->prepareStatement("SELECT LAST_INSERT_ID() AS new_id"));
            std::unique_ptr<sql::ResultSet> idRes(idStmt->executeQuery());
            if (!idRes->next())
            {
                throw DatabaseException("Failed to retrieve new person_id.");
            }
            int newPersonId = idRes->getInt("new_id");
            person.setPersonId(newPersonId);

            Role role = person.getRole();
            if (role == Role::Student)
            {
                const auto &s = static_cast<const Student &>(person);
                std::unique_ptr<sql::PreparedStatement> subStmt(conn->prepareStatement(
                    "INSERT INTO students (person_id, student_number, programme_id, admission_year, current_level) "
                    "VALUES (?, ?, ?, ?, ?)"));
                subStmt->setInt(1, newPersonId);
                subStmt->setString(2, s.getStudentNumber());
                subStmt->setInt(3, s.getProgrammeId());
                subStmt->setInt(4, s.getAdmissionYear());
                subStmt->setInt(5, s.getCurrentLevel());
                subStmt->executeUpdate();
            }
            else if (role == Role::Faculty)
            {
                const auto &f = static_cast<const Faculty &>(person);
                std::unique_ptr<sql::PreparedStatement> subStmt(conn->prepareStatement(
                    "INSERT INTO faculty (person_id, staff_code, department_id, academic_rank, specialization) "
                    "VALUES (?, ?, ?, ?, NULLIF(?, ''))"));
                subStmt->setInt(1, newPersonId);
                subStmt->setString(2, f.getStaffCode());
                subStmt->setInt(3, f.getDepartmentId());
                subStmt->setString(4, f.getAcademicRank());
                subStmt->setString(5, f.getSpecialization());
                subStmt->executeUpdate();
            }
            else if (role == Role::Admin)
            {
                const auto &a = static_cast<const Admin &>(person);
                std::unique_ptr<sql::PreparedStatement> subStmt(conn->prepareStatement(
                    "INSERT INTO admins (person_id, admin_code, office_location, privilege_level) "
                    "VALUES (?, ?, NULLIF(?, ''), ?)"));
                subStmt->setInt(1, newPersonId);
                subStmt->setString(2, a.getAdminCode());
                subStmt->setString(3, a.getOfficeLocation());
                subStmt->setInt(4, a.getPrivilegeLevel());
                subStmt->executeUpdate();
            }
            else
            {
                throw std::invalid_argument("Unsupported person role for account creation.");
            }

            std::string passwordHash = hashPassword(plainPassword);
            std::unique_ptr<sql::PreparedStatement> userStmt(conn->prepareStatement(
                "INSERT INTO users (person_id, role_id, username, password_hash, password_salt, is_active) "
                "VALUES (?, ?, ?, ?, '', ?)"));
            userStmt->setInt(1, newPersonId);
            userStmt->setInt(2, getRoleIdFor(role));
            userStmt->setString(3, username);
            userStmt->setString(4, passwordHash);
            userStmt->setBoolean(5, person.getIsActive());
            userStmt->executeUpdate();

            db().commit();
            return true;
        }
        catch (const sql::SQLException &e)
        {
            if (startedTx)
            {
                try
                {
                    db().rollback();
                }
                catch (...)
                {
                }
            }
            throw DatabaseException("Create person/account failed: " + std::string(e.what()));
        }
        catch (...)
        {
            if (startedTx)
            {
                try
                {
                    db().rollback();
                }
                catch (...)
                {
                }
            }
            throw;
        }
    }

    std::unique_ptr<Person> AuthService::getPersonById(int personId) const
    {
        if (personId <= 0)
        {
            return nullptr;
        }

        try
        {
            sql::Connection *conn = db().getConnection();
            std::unique_ptr<sql::PreparedStatement> stmt(conn->prepareStatement(
                "SELECT p.person_id, p.first_name, p.last_name, p.email, p.phone, "
                "       DATE_FORMAT(p.date_of_birth, '%Y-%m-%d') AS dob, p.is_active, "
                "       r.role_name, "
                "       s.student_number, s.programme_id, s.admission_year, s.current_level, "
                "       f.staff_code, f.department_id, f.academic_rank, f.specialization, "
                "       a.admin_code, a.office_location, a.privilege_level "
                "FROM persons p "
                "LEFT JOIN users u ON p.person_id = u.person_id "
                "LEFT JOIN roles r ON u.role_id = r.role_id "
                "LEFT JOIN students s ON p.person_id = s.person_id "
                "LEFT JOIN faculty f ON p.person_id = f.person_id "
                "LEFT JOIN admins a ON p.person_id = a.person_id "
                "WHERE p.person_id = ? LIMIT 1"));
            stmt->setInt(1, personId);
            std::unique_ptr<sql::ResultSet> res(stmt->executeQuery());

            if (!res->next())
            {
                return nullptr;
            }

            Role role = Role::Guest;
            if (!res->isNull("role_name"))
            {
                role = stringToRole(res->getString("role_name"));
            }
            else if (!res->isNull("student_number"))
            {
                role = Role::Student;
            }
            else if (!res->isNull("staff_code"))
            {
                role = Role::Faculty;
            }
            else if (!res->isNull("admin_code"))
            {
                role = Role::Admin;
            }

            std::string firstName = res->getString("first_name");
            std::string lastName = res->getString("last_name");
            std::string email = res->getString("email");
            std::string phone = res->isNull("phone") ? "" : res->getString("phone");
            std::string dob = res->isNull("dob") ? "" : res->getString("dob");
            bool isActive = res->getBoolean("is_active");

            if (role == Role::Student)
            {
                return std::make_unique<Student>(
                    personId, firstName, lastName, email,
                    res->isNull("student_number") ? "" : res->getString("student_number"),
                    res->isNull("programme_id") ? 1 : res->getInt("programme_id"),
                    res->isNull("admission_year") ? 2026 : res->getInt("admission_year"),
                    res->isNull("current_level") ? 100 : res->getInt("current_level"),
                    phone, dob, isActive);
            }
            if (role == Role::Faculty)
            {
                return std::make_unique<Faculty>(
                    personId, firstName, lastName, email,
                    res->isNull("staff_code") ? "" : res->getString("staff_code"),
                    res->isNull("department_id") ? 1 : res->getInt("department_id"),
                    res->isNull("academic_rank") ? "Lecturer" : res->getString("academic_rank"),
                    res->isNull("specialization") ? "" : res->getString("specialization"),
                    phone, dob, isActive);
            }
            if (role == Role::Admin)
            {
                return std::make_unique<Admin>(
                    personId, firstName, lastName, email,
                    res->isNull("admin_code") ? "" : res->getString("admin_code"),
                    res->isNull("office_location") ? "" : res->getString("office_location"),
                    res->isNull("privilege_level") ? 1 : res->getInt("privilege_level"),
                    phone, dob, isActive);
            }

            return nullptr;
        }
        catch (const sql::SQLException &e)
        {
            throw DatabaseException("Fetch person failed: " + std::string(e.what()));
        }
    }

    bool AuthService::updatePerson(const Person &person)
    {
        requirePermission(Permission::ManageUsers);
        int id = person.getPersonId();
        if (id <= 0)
        {
            return false;
        }

        bool startedTx = false;
        try
        {
            sql::Connection *conn = db().getConnection();
            db().beginTransaction();
            startedTx = true;

            std::unique_ptr<sql::PreparedStatement> personStmt(conn->prepareStatement(
                "UPDATE persons "
                "SET first_name = ?, last_name = ?, email = ?, "
                "    phone = NULLIF(?, ''), date_of_birth = NULLIF(?, ''), is_active = ? "
                "WHERE person_id = ?"));
            personStmt->setString(1, person.getFirstName());
            personStmt->setString(2, person.getLastName());
            personStmt->setString(3, person.getEmail());
            personStmt->setString(4, person.getPhone());
            personStmt->setString(5, person.getDateOfBirth());
            personStmt->setBoolean(6, person.getIsActive());
            personStmt->setInt(7, id);
            int affected = personStmt->executeUpdate();

            Role role = person.getRole();
            if (role == Role::Student)
            {
                const auto &s = static_cast<const Student &>(person);
                std::unique_ptr<sql::PreparedStatement> subStmt(conn->prepareStatement(
                    "UPDATE students "
                    "SET student_number = ?, programme_id = ?, admission_year = ?, current_level = ? "
                    "WHERE person_id = ?"));
                subStmt->setString(1, s.getStudentNumber());
                subStmt->setInt(2, s.getProgrammeId());
                subStmt->setInt(3, s.getAdmissionYear());
                subStmt->setInt(4, s.getCurrentLevel());
                subStmt->setInt(5, id);
                subStmt->executeUpdate();
            }
            else if (role == Role::Faculty)
            {
                const auto &f = static_cast<const Faculty &>(person);
                std::unique_ptr<sql::PreparedStatement> subStmt(conn->prepareStatement(
                    "UPDATE faculty "
                    "SET staff_code = ?, department_id = ?, academic_rank = ?, specialization = NULLIF(?, '') "
                    "WHERE person_id = ?"));
                subStmt->setString(1, f.getStaffCode());
                subStmt->setInt(2, f.getDepartmentId());
                subStmt->setString(3, f.getAcademicRank());
                subStmt->setString(4, f.getSpecialization());
                subStmt->setInt(5, id);
                subStmt->executeUpdate();
            }
            else if (role == Role::Admin)
            {
                const auto &a = static_cast<const Admin &>(person);
                std::unique_ptr<sql::PreparedStatement> subStmt(conn->prepareStatement(
                    "UPDATE admins "
                    "SET admin_code = ?, office_location = NULLIF(?, ''), privilege_level = ? "
                    "WHERE person_id = ?"));
                subStmt->setString(1, a.getAdminCode());
                subStmt->setString(2, a.getOfficeLocation());
                subStmt->setInt(3, a.getPrivilegeLevel());
                subStmt->setInt(4, id);
                subStmt->executeUpdate();
            }

            db().commit();

            if (currentPersonId_ == id)
            {
                currentPerson_ = person.clone();
                currentRole_ = person.getRole();
            }

            return affected > 0;
        }
        catch (const sql::SQLException &e)
        {
            if (startedTx)
            {
                try
                {
                    db().rollback();
                }
                catch (...)
                {
                }
            }
            throw DatabaseException("Update person failed: " + std::string(e.what()));
        }
        catch (...)
        {
            if (startedTx)
            {
                try
                {
                    db().rollback();
                }
                catch (...)
                {
                }
            }
            throw;
        }
    }

    bool AuthService::deactivatePerson(int personId)
    {
        requirePermission(Permission::ManageUsers);
        if (personId <= 0)
        {
            return false;
        }

        bool startedTx = false;
        try
        {
            sql::Connection *conn = db().getConnection();
            db().beginTransaction();
            startedTx = true;

            std::unique_ptr<sql::PreparedStatement> pStmt(conn->prepareStatement(
                "UPDATE persons SET is_active = FALSE WHERE person_id = ?"));
            pStmt->setInt(1, personId);
            int affected = pStmt->executeUpdate();

            std::unique_ptr<sql::PreparedStatement> uStmt(conn->prepareStatement(
                "UPDATE users SET is_active = FALSE WHERE person_id = ?"));
            uStmt->setInt(1, personId);
            uStmt->executeUpdate();

            db().commit();

            if (currentPersonId_ == personId && currentPerson_)
            {
                currentPerson_->setActive(false);
            }

            return affected > 0;
        }
        catch (const sql::SQLException &e)
        {
            if (startedTx)
            {
                try
                {
                    db().rollback();
                }
                catch (...)
                {
                }
            }
            throw DatabaseException("Deactivate person failed: " + std::string(e.what()));
        }
        catch (...)
        {
            if (startedTx)
            {
                try
                {
                    db().rollback();
                }
                catch (...)
                {
                }
            }
            throw;
        }
    }

}