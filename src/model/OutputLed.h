#ifndef OUTPUTLED_H
#define OUTPUTLED_H

#include "Component.h"
#include <string>

using namespace std;

// A circuit output: one input pin and no output pin, it lights when its input reads as 1
// The LEDs are the output columns of the truth table
class OutputLed : public Component
{
    public:
        OutputLed();
        OutputLed(const string& givenName);
        bool isLit() const;
        bool isCircuitOutput() const override;
        double getOutputVoltage() const override;
        void evaluate(double currentTime, double dt) override;
        string describe() const override;
        string typeName() const override;
};

#endif
