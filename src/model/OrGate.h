#ifndef ORGATE_H
#define ORGATE_H

#include "LogicGate.h"
#include <string>

using namespace std;

// Author: Hatim Shabbir (Member B)
class OrGate : public LogicGate
{
    public:
        OrGate();
        OrGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
};

#endif
