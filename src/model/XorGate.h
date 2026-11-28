#ifndef XORGATE_H
#define XORGATE_H

#include "LogicGate.h"
#include <string>

using namespace std;

class XorGate : public LogicGate
{
    public:
        XorGate();
        XorGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        string describe() const override;
        string typeName() const override;
};

#endif
