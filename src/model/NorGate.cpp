#include "NorGate.h"

using namespace std;

NorGate::NorGate() : NorGate("NOR")
{
}

NorGate::NorGate(const string& givenName) : OrGate(givenName)
{
}

bool NorGate::compute(bool firstInput, bool secondInput) const
{
    return !OrGate::compute(firstInput, secondInput);
}

string NorGate::describe() const
{
    return "NOR Gate";
}

string NorGate::typeName() const
{
    return "NOR";
}
