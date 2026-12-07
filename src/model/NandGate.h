#ifndef NANDGATE_H
#define NANDGATE_H

#include "AndGate.h"
#include <string>

using namespace std;

// Author: Hatim Shabbir (Member B)
class NandGate : public AndGate
{
    public:
        NandGate();
        NandGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
};

#endif
