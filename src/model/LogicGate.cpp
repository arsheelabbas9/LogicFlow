#include "LogicGate.h"

using namespace std;

// A plain gate has two inputs, the concrete gates pick their own count
LogicGate::LogicGate() : LogicGate("Gate", 2)
{
}

LogicGate::LogicGate(const string& givenName, int givenInputCount) : Component(givenName)
{
    int inputCount = givenInputCount;

    // Gates here have one input (NOT) or two inputs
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
        addPin(PIN_INPUT);
    }

    addPin(PIN_OUTPUT);
}

// Reads the inputs as 0 or 1, asks compute() and writes 5 V or 0 V on the output
// Time is not used: gates react at once, the one-step delay comes from the wires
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

    pins[num_pins - 1].setVoltage(compute(firstInput, secondInput) ? HIGH_VOLTAGE : LOW_VOLTAGE);
}
