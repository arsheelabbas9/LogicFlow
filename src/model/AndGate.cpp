// Author: Hatim Shabbir (Member B)
#include "AndGate.h"

using namespace std;

AndGate::AndGate() : AndGate("AND")
{
}

AndGate::AndGate(const string& givenName) : LogicGate(givenName, 2)
{
}

bool AndGate::compute(bool firstInput, bool secondInput) const
{
    return firstInput && secondInput;
}

Component* AndGate::clone() const
{
    return new AndGate(*this);
}

string AndGate::describe() const
{
    return "AND Gate";
}

string AndGate::typeName() const
{
    return "AND";
}
