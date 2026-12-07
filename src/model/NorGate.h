#ifndef NORGATE_H
#define NORGATE_H

#include "OrGate.h"
#include <string>

using namespace std;

// Author: Hatim Shabbir (Member B)
class NorGate : public OrGate
{
    public:
        NorGate();
        NorGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
};

#endif
