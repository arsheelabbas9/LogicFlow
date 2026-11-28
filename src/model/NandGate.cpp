#include "NandGate.h"

using namespace std;

NandGate::NandGate() : NandGate("NAND")
{
}

NandGate::NandGate(const string& givenName) : AndGate(givenName)
{
}

bool NandGate::compute(bool firstInput, bool secondInput) const
{
    return !AndGate::compute(firstInput, secondInput);
}

string NandGate::describe() const
{
    return "NAND Gate";
}

string NandGate::typeName() const
{
    return "NAND";
}
