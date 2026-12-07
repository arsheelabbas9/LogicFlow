// Author: Hatim Shabbir (Member B)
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

Component* OrGate::clone() const
{
    return new OrGate(*this);
}

string OrGate::describe() const
{
    return "OR Gate";
}

string OrGate::typeName() const
{
    return "OR";
}
