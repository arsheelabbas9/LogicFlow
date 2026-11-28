#ifndef NOTGATE_H
#define NOTGATE_H

#include "LogicGate.h"
#include <string>

using namespace std;

class NotGate : public LogicGate
{
    public:
        NotGate();
        NotGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        string describe() const override;
        string typeName() const override;
};

#endif
