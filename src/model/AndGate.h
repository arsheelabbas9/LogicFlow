#ifndef ANDGATE_H
#define ANDGATE_H

#include "LogicGate.h"
#include <string>

using namespace std;

// Author: Hatim Shabbir (Member B)
class AndGate : public LogicGate
{
    public:
        AndGate();
        AndGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
};

#endif
