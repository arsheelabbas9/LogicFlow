// Author: Hatim Shabbir (Member B)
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

Component* XorGate::clone() const
{
    return new XorGate(*this);
}

string XorGate::describe() const
{
    return "XOR Gate";
}

string XorGate::typeName() const
{
    return "XOR";
}
