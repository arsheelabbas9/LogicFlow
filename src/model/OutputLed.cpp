#include "OutputLed.h"

using namespace std;

OutputLed::OutputLed() : OutputLed("LED")
{
}

OutputLed::OutputLed(const string& givenName) : Component(givenName)
{
    addPin(PIN_INPUT);
}

bool OutputLed::isLit() const
{
    return pins[0].isHigh();
}

bool OutputLed::isCircuitOutput() const
{
    return true;
}

// An LED has no output pin, so its "output" is the voltage it is showing
double OutputLed::getOutputVoltage() const
{
    return pins[0].getVoltage();
}

// Nothing to compute, the wire into it already set the input pin
void OutputLed::evaluate(double currentTime, double dt)
{
    (void)currentTime;
    (void)dt;
}

string OutputLed::describe() const
{
    return "LED";
}

string OutputLed::typeName() const
{
    return "LED";
}
