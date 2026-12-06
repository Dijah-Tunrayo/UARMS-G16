#include "Fee.h"
#include <stdexcept>
#include <iomanip>

using namespace std;

Fee::Fee()
    : feeId_(0), studentId_(0), semester_(""), description_(""),
      amountDue_(0.0), amountPaid_(0.0), status_("UNPAID") {}

Fee::Fee(int feeId, int studentId, const string &semester,
         const string &description, double amountDue, double amountPaid)
    : feeId_(feeId), studentId_(studentId), semester_(semester),
      description_(description), amountDue_(amountDue), amountPaid_(amountPaid)
{
    if (amountDue_ < 0.0 || amountPaid_ < 0.0)
    {
        throw invalid_argument("Fee amounts cannot be negative.");
    }
    refreshStatus();
}

void Fee::refreshStatus()
{
    if (getOutstandingBalance() <= 0.005)
    {
        status_ = "PAID";
    }
    else if (amountPaid_ > 0.0)
    {
        status_ = "PARTIAL";
    }
    else
    {
        status_ = "UNPAID";
    }
}

int Fee::getFeeId() const { return feeId_; }
int Fee::getStudentId() const { return studentId_; }
string Fee::getSemester() const { return semester_; }
string Fee::getDescription() const { return description_; }
double Fee::getAmountDue() const { return amountDue_; }
double Fee::getAmountPaid() const { return amountPaid_; }

double Fee::getOutstandingBalance() const
{
    double bal = amountDue_ - amountPaid_;
    return bal > 0.0 ? bal : 0.0;
}

string Fee::getStatus() const { return status_; }

void Fee::setAmountDue(double amountDue)
{
    if (amountDue < 0.0)
    {
        throw invalid_argument("Amount due cannot be negative.");
    }
    amountDue_ = amountDue;
    refreshStatus();
}

void Fee::applyPayment(double amount)
{
    if (amount <= 0.0)
    {
        throw invalid_argument("Payment amount must be greater than zero.");
    }
    if (amount > getOutstandingBalance() + 0.005)
    {
        throw runtime_error("Payment exceeds outstanding balance.");
    }
    amountPaid_ += amount;
    refreshStatus();
}

void Fee::bindStudent(const Student & /*student*/, int studentId)
{
    studentId_ = studentId;
}

bool Fee::save(DatabaseConnection & /*db*/) const
{
    return true;
}

bool Fee::updateBalance(DatabaseConnection & /*db*/) const
{
    return true;
}

vector<Fee> Fee::fetchByStudent(DatabaseConnection & /*db*/, int /*studentId*/)
{
    return {};
}

bool Fee::operator<(const Fee &other) const
{
    if (studentId_ != other.studentId_)
        return studentId_ < other.studentId_;
    if (semester_ != other.semester_)
        return semester_ < other.semester_;
    return getOutstandingBalance() > other.getOutstandingBalance();
}

ostream &operator<<(ostream &os, const Fee &fee)
{
    os << fixed << setprecision(2)
       << "Fee#" << fee.feeId_ << " | Student:" << fee.studentId_
       << " | " << fee.semester_ << " | Due:" << fee.amountDue_
       << " | Paid:" << fee.amountPaid_ << " | Bal:" << fee.getOutstandingBalance()
       << " | " << fee.status_;
    return os;
}