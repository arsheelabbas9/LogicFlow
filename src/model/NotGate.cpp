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

string NotGate::describe() const
{
    return "NOT Gate";
}

// The word used for this part in saved circuit files
string NotGate::typeName() const
{
    return "NOT";
}
