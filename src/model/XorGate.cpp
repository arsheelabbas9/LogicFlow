#include "XorGate.h"

using namespace std;

XorGate::XorGate() : XorGate("XOR")
{
}

XorGate::XorGate(const string& givenName) : LogicGate(givenName, 2)
{
}

bool XorGate::compute(bool firstInput, bool secondInput) const
{
    return firstInput != secondInput;
}

string XorGate::describe() const
{
    return "XOR Gate";
}

// The word used for this part in saved circuit files
string XorGate::typeName() const
{
    return "XOR";
}
