#include "XnorGate.h"

using namespace std;

XnorGate::XnorGate() : XnorGate("XNOR")
{
}

XnorGate::XnorGate(const string& givenName) : XorGate(givenName)
{
}

bool XnorGate::compute(bool firstInput, bool secondInput) const
{
    return !XorGate::compute(firstInput, secondInput);
}

string XnorGate::describe() const
{
    return "XNOR Gate";
}

string XnorGate::typeName() const
{
    return "XNOR";
}
