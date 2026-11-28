#include "Pin.h"

using namespace std;

Pin::Pin() : pin_index(0), direction(PIN_INPUT), voltage(LOW_VOLTAGE)
{
}

Pin::Pin(int givenIndex, int givenDirection) : pin_index(givenIndex), direction(givenDirection), voltage(LOW_VOLTAGE)
{
}

int Pin::getIndex() const
{
    return pin_index;
}

int Pin::getDirection() const
{
    return direction;
}

double Pin::getVoltage() const
{
    return voltage;
}

void Pin::setVoltage(double givenVoltage)
{
    voltage = givenVoltage;
}

bool Pin::isHigh() const
{
    return voltage > THRESHOLD_VOLTAGE;
}

bool Pin::isInput() const
{
    return direction == PIN_INPUT;
}

bool Pin::isOutput() const
{
    return direction == PIN_OUTPUT;
}

// Two pins are equal when they read as the same logic level
bool Pin::operator==(const Pin& otherPin) const
{
    return isHigh() == otherPin.isHigh();
}

bool Pin::operator!=(const Pin& otherPin) const
{
    return !(*this == otherPin);
}

ostream& operator<<(ostream& out, const Pin& pin)
{
    out << "Pin " << pin.pin_index << (pin.isOutput() ? " (output) " : " (input) ") << pin.voltage << " V";
    return out;
}
