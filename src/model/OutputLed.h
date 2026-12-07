#ifndef OUTPUTLED_H
#define OUTPUTLED_H

#include "Component.h"
#include <string>

using namespace std;

// Author: Arsheel Abbas (Member A)
class OutputLed : public Component
{
    public:
        OutputLed();
        OutputLed(const string& givenName);
        bool isLit() const;
        bool isCircuitOutput() const override;
        double getOutputVoltage() const override;
        void evaluate(double currentTime, double dt) override;
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
};

#endif
