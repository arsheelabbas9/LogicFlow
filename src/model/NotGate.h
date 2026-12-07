#ifndef NOTGATE_H
#define NOTGATE_H

#include "LogicGate.h"
#include <string>

using namespace std;

// Author: Hatim Shabbir (Member B)
class NotGate : public LogicGate
{
    public:
        NotGate();
        NotGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
};

#endif
