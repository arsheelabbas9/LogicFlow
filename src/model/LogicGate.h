#ifndef LOGICGATE_H
#define LOGICGATE_H

#include "Component.h"
#include <string>

using namespace std;

// Author: Hatim Shabbir (Member B)
class LogicGate : public Component
{
    public:
        LogicGate();
        LogicGate(const string& givenName, int givenInputCount);
        void evaluate(double currentTime, double dt) override;
        virtual bool compute(bool firstInput, bool secondInput) const = 0;
};

#endif
