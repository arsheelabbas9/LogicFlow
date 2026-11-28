#ifndef NORGATE_H
#define NORGATE_H

#include "OrGate.h"
#include <string>

using namespace std;

// Reuses OrGate: the answer is the parent's answer turned upside down
class NorGate : public OrGate
{
    public:
        NorGate();
        NorGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        string describe() const override;
        string typeName() const override;
};

#endif
