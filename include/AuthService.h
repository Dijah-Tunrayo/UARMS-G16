#ifndef UARMS_AUTH_SERVICE_H
#define UARMS_AUTH_SERVICE_H

#include "Person.h"
#include <memory>
#include <string>

class DatabaseConnection;

namespace uarms
{

    enum class Permission
    {
        ManageUsers,
        ManageCourses,
        EnrollInCourses,
        AssignOrModifyGrades,
        ViewOwnTranscript,
        ViewAllTranscripts,
        ManageFeesAndPayments,
        GenerateGraduationList
    };

    class AuthService
    {
    private:
        Role currentRole_;
        int currentPersonId_;
        int currentUserId_;
        std::string currentUsername_;
        std::unique_ptr<Person> currentPerson_;

        DatabaseConnection &db() const;
        static int getRoleIdFor(Role role);

    public:
        AuthService();

        static std::string hashPassword(const std::string &plainPassword);
        static bool verifyPassword(const std::string &plainPassword, const std::string &storedHash);

        bool login(const std::string &username, const std::string &plainPassword);
        void logout();
        bool isLoggedIn() const;
        Role getCurrentRole() const;
        int getCurrentPersonId() const;
        int getCurrentUserId() const;
        const std::string &getCurrentUsername() const;
        const Person *getCurrentPerson() const;

        static bool roleAllows(Role role, Permission permission);
        bool can(Permission permission) const;
        void requirePermission(Permission permission) const;

        // People & account CRUD against MySQL via DatabaseConnection
        bool createPersonAccount(Person &person,
                                 const std::string &username,
                                 const std::string &plainPassword);
        std::unique_ptr<Person> getPersonById(int personId) const;
        bool updatePerson(const Person &person);
        bool deactivatePerson(int personId);
    };

}

#endif