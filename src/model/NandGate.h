#ifndef NANDGATE_H
#define NANDGATE_H

#include "AndGate.h"
#include <string>

using namespace std;

// Reuses AndGate: the answer is the parent's answer turned upside down
class NandGate : public AndGate
{
    public:
        NandGate();
        NandGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        string describe() const override;
        string typeName() const override;
};

#endif
