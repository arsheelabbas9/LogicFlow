#ifndef XORGATE_H
#define XORGATE_H

#include "LogicGate.h"
#include <string>

using namespace std;

// Author: Hatim Shabbir (Member B)
class XorGate : public LogicGate
{
    public:
        XorGate();
        XorGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
};

#endif
