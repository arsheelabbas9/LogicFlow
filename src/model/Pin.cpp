// Author: Arsheel Abbas (Member A)
#include "Pin.h"

using namespace std;

Pin::Pin() : pin_index(0), direction(Constants::PIN_INPUT), voltage(Constants::LOW_VOLTAGE)
{
}

Pin::Pin(int givenIndex, int givenDirection) : pin_index(givenIndex), direction(givenDirection), voltage(Constants::LOW_VOLTAGE)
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
    return Constants::isHighVoltage(voltage);
}

bool Pin::isInput() const
{
    return direction == Constants::PIN_INPUT;
}

bool Pin::isOutput() const
{
    return direction == Constants::PIN_OUTPUT;
}

bool Pin::operator==(const Pin& otherPin) const
{
    return isHigh() == otherPin.isHigh();
}

bool Pin::operator!=(const Pin& otherPin) const
{
    return !(*this == otherPin);
}

bool Pin::operator<(const Pin& otherPin) const
{
    return voltage < otherPin.voltage;
}

bool Pin::operator>(const Pin& otherPin) const
{
    return voltage > otherPin.voltage;
}

ostream& operator<<(ostream& out, const Pin& pin)
{
    out << "Pin " << pin.pin_index << (pin.isOutput() ? " (output) " : " (input) ") << pin.voltage << " V";
    return out;
}
