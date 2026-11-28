#ifndef XNORGATE_H
#define XNORGATE_H

#include "XorGate.h"
#include <string>

using namespace std;

// Reuses XorGate: the answer is the parent's answer turned upside down
class XnorGate : public XorGate
{
    public:
        XnorGate();
        XnorGate(const string& givenName);
        bool compute(bool firstInput, bool secondInput) const override;
        string describe() const override;
        string typeName() const override;
};

#endif
