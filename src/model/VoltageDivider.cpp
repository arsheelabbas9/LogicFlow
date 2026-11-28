#include "VoltageDivider.h"

using namespace std;

VoltageDivider::VoltageDivider() : VoltageDivider("Div", 1000.0, 1000.0)
{
}

VoltageDivider::VoltageDivider(const string& givenName) : VoltageDivider(givenName, 1000.0, 1000.0)
{
}

VoltageDivider::VoltageDivider(const string& givenName, double givenR1, double givenR2)
    : Component(givenName), resistance_1(givenR1 > 0.0 ? givenR1 : 1000.0), resistance_2(givenR2 > 0.0 ? givenR2 : 1000.0)
{
    addPin(PIN_INPUT);
    addPin(PIN_OUTPUT);
}

double VoltageDivider::getResistance1() const
{
    return resistance_1;
}

double VoltageDivider::getResistance2() const
{
    return resistance_2;
}

double VoltageDivider::getRatio() const
{
    return resistance_2 / (resistance_1 + resistance_2);
}

// An ideal divider reacts at once, so time is not used
void VoltageDivider::evaluate(double currentTime, double dt)
{
    (void)currentTime;
    (void)dt;
    pins[1].setVoltage(pins[0].getVoltage() * getRatio());
}

string VoltageDivider::describe() const
{
    return "Voltage Divider";
}

string VoltageDivider::typeName() const
{
    return "DIVIDER";
}

int VoltageDivider::getParameterCount() const
{
    return 2;
}

string VoltageDivider::getParameterName(int index) const
{
    if (index == 0)
    {
        return "R1 (ohm)";
    }

    return index == 1 ? "R2 (ohm)" : "";
}

double VoltageDivider::getParameter(int index) const
{
    if (index == 0)
    {
        return resistance_1;
    }

    return index == 1 ? resistance_2 : 0.0;
}

// Resistances must be positive
bool VoltageDivider::setParameter(int index, double givenValue)
{
    if (givenValue <= 0.0)
    {
        return false;
    }

    if (index == 0)
    {
        resistance_1 = givenValue;
        return true;
    }

    if (index == 1)
    {
        resistance_2 = givenValue;
        return true;
    }

    return false;
}
