// Author: Arsheel Abbas (Member A)
#include "InputSwitch.h"

using namespace std;

InputSwitch::InputSwitch() : InputSwitch("SW", false)
{
}

InputSwitch::InputSwitch(const string& givenName) : InputSwitch(givenName, false)
{
}

InputSwitch::InputSwitch(const string& givenName, bool givenState) : Component(givenName), state(givenState)
{
    addPin(Constants::PIN_OUTPUT);
}

bool InputSwitch::getState() const
{
    return state;
}

void InputSwitch::setState(bool givenState)
{
    state = givenState;
}

void InputSwitch::toggle()
{
    state = !state;
}

bool InputSwitch::isCircuitInput() const
{
    return true;
}

void InputSwitch::evaluate(double currentTime, double dt)
{
    (void)currentTime;
    (void)dt;
    pins[0].setVoltage(state ? Constants::HIGH_VOLTAGE : Constants::LOW_VOLTAGE);
}

Component* InputSwitch::clone() const
{
    return new InputSwitch(*this);
}

string InputSwitch::describe() const
{
    return "Switch";
}

string InputSwitch::typeName() const
{
    return "SWITCH";
}

int InputSwitch::getParameterCount() const
{
    return 1;
}

string InputSwitch::getParameterName(int index) const
{
    return index == 0 ? "State (0 or 1)" : "";
}

double InputSwitch::getParameter(int index) const
{
    return (index == 0 && state) ? 1.0 : 0.0;
}

bool InputSwitch::setParameter(int index, double givenValue)
{
    if (index != 0 || (givenValue != 0.0 && givenValue != 1.0))
    {
        return false;
    }

    state = givenValue == 1.0;
    return true;
}
