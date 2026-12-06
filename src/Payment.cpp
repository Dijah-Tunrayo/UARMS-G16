#include "Payment.h"
#include <stdexcept>
#include <iomanip>

using namespace std;

Payment::Payment()
    : paymentId_(0), feeId_(0), studentId_(0), amount_(0.0),
      paymentMethod_("CASH"), referenceCode_("") {}

Payment::Payment(int paymentId, int feeId, int studentId, double amount,
                 const string &paymentMethod, const string &referenceCode)
    : paymentId_(paymentId), feeId_(feeId), studentId_(studentId),
      amount_(amount), paymentMethod_(paymentMethod), referenceCode_(referenceCode)
{
    if (amount_ <= 0.0)
    {
        throw invalid_argument("Payment amount must be positive.");
    }
    if (referenceCode_.empty())
    {
        throw invalid_argument("Payment reference code is required.");
    }
}

int Payment::getPaymentId() const { return paymentId_; }
int Payment::getFeeId() const { return feeId_; }
int Payment::getStudentId() const { return studentId_; }
double Payment::getAmount() const { return amount_; }
string Payment::getPaymentMethod() const { return paymentMethod_; }
string Payment::getReferenceCode() const { return referenceCode_; }

void Payment::processAgainst(Fee &targetFee)
{
    if (targetFee.getFeeId() != feeId_)
    {
        throw invalid_argument("Payment feeId does not match target Fee.");
    }
    targetFee.applyPayment(amount_);
}

bool Payment::save(DatabaseConnection & /*db*/) const
{
    return true;
}

vector<Payment> Payment::fetchByFee(DatabaseConnection & /*db*/, int /*feeId*/)
{
    return {};
}

bool Payment::operator<(const Payment &other) const
{
    return paymentId_ < other.paymentId_;
}

ostream &operator<<(ostream &os, const Payment &payment)
{
    os << fixed << setprecision(2)
       << "Payment#" << payment.paymentId_ << " | Ref:" << payment.referenceCode_
       << " | Fee#" << payment.feeId_ << " | Amt:" << payment.amount_
       << " | " << payment.paymentMethod_;
    return os;
}