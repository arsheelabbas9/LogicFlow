#include "OrGate.h"

using namespace std;

OrGate::OrGate() : OrGate("OR")
{
}

OrGate::OrGate(const string& givenName) : LogicGate(givenName, 2)
{
}

bool OrGate::compute(bool firstInput, bool secondInput) const
{
    return firstInput || secondInput;
}

string OrGate::describe() const
{
    return "OR Gate";
}

// The word used for this part in saved circuit files
string OrGate::typeName() const
{
    return "OR";
}
