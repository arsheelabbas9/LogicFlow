#ifndef LOGICGATE_H
#define LOGICGATE_H

#include "Component.h"
#include <string>

using namespace std;

// Abstract gate: evaluate() is written once here, each concrete gate only says what compute() returns
class LogicGate : public Component
{
    public:
        LogicGate();
        LogicGate(const string& givenName, int givenInputCount);
        void evaluate(double currentTime, double dt) override;
        virtual bool compute(bool firstInput, bool secondInput) const = 0;
};

#endif
