#ifndef ORGATE_H
#define ORGATE_H

#include "LogicGate.h"
#include <string>

using namespace std;

class OrGate : public LogicGate
{
    public:
        OrGate();
        OrGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        string describe() const override;
        string typeName() const override;
};

#endif
