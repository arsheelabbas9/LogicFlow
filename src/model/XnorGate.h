#ifndef XNORGATE_H
#define XNORGATE_H

#include "XorGate.h"
#include <string>

using namespace std;

// Author: Hatim Shabbir (Member B)
class XnorGate : public XorGate
{
    public:
        XnorGate();
        XnorGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
};

#endif
