// Author: Hatim Shabbir (Member B)
#include "LogicGate.h"

using namespace std;

LogicGate::LogicGate() : LogicGate("Gate", 2)
{
}

LogicGate::LogicGate(const string& givenName, int givenInputCount) : Component(givenName)
{
    int inputCount = givenInputCount;

    if (inputCount < 1)
    {
        inputCount = 1;
    }

    if (inputCount > 2)
    {
        inputCount = 2;
    }

    for (int i = 0; i < inputCount; i++)
    {
        addPin(Constants::PIN_INPUT);
    }

    addPin(Constants::PIN_OUTPUT);
}

void LogicGate::evaluate(double currentTime, double dt)
{
    (void)currentTime;
    (void)dt;
    bool firstInput = pins[0].isHigh();
    bool secondInput = false;

    if (countInputPins() == 2)
    {
        secondInput = pins[1].isHigh();
    }

    pins[num_pins - 1].setVoltage(compute(firstInput, secondInput) ? Constants::HIGH_VOLTAGE : Constants::LOW_VOLTAGE);
}
