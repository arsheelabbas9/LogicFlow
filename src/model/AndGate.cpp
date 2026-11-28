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

string AndGate::describe() const
{
    return "AND Gate";
}

// The word used for this part in saved circuit files
string AndGate::typeName() const
{
    return "AND";
}
