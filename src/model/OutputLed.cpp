// Author: Arsheel Abbas (Member A)
#include "OutputLed.h"

using namespace std;

OutputLed::OutputLed() : OutputLed("LED")
{
}

OutputLed::OutputLed(const string& givenName) : Component(givenName)
{
    addPin(Constants::PIN_INPUT);
}

bool OutputLed::isLit() const
{
    return pins[0].isHigh();
}

bool OutputLed::isCircuitOutput() const
{
    return true;
}

double OutputLed::getOutputVoltage() const
{
    return pins[0].getVoltage();
}

void OutputLed::evaluate(double currentTime, double dt)
{
    (void)currentTime;
    (void)dt;
}

Component* OutputLed::clone() const
{
    return new OutputLed(*this);
}

string OutputLed::describe() const
{
    return "LED";
}

string OutputLed::typeName() const
{
    return "LED";
}
