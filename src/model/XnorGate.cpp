// Author: Hatim Shabbir (Member B)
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

Component* XnorGate::clone() const
{
    return new XnorGate(*this);
}

string XnorGate::describe() const
{
    return "XNOR Gate";
}

string XnorGate::typeName() const
{
    return "XNOR";
}
