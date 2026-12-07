// Author: Hatim Shabbir (Member B)
#include "NotGate.h"

using namespace std;

NotGate::NotGate() : NotGate("NOT")
{
}

NotGate::NotGate(const string& givenName) : LogicGate(givenName, 1)
{
}

bool NotGate::compute(bool firstInput, bool secondInput) const
{
    (void)secondInput;
    return !firstInput;
}

Component* NotGate::clone() const
{
    return new NotGate(*this);
}

string NotGate::describe() const
{
    return "NOT Gate";
}

string NotGate::typeName() const
{
    return "NOT";
}
