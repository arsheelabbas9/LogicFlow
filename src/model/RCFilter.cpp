#include "RCFilter.h"
#include <cmath>

using namespace std;

// 1 kohm and 1 uF give RC = 1 ms, the values used in proposal section 1.7
RCFilter::RCFilter() : RCFilter("RC", 1000.0, 0.000001)
{
}

RCFilter::RCFilter(const string& givenName) : RCFilter(givenName, 1000.0, 0.000001)
{
}

RCFilter::RCFilter(const string& givenName, double givenResistance, double givenCapacitance)
    : Component(givenName), resistance(givenResistance > 0.0 ? givenResistance : 1000.0),
      capacitance(givenCapacitance > 0.0 ? givenCapacitance : 0.000001), capacitor_voltage(0.0)
{
    addPin(PIN_INPUT);
    addPin(PIN_OUTPUT);
}

double RCFilter::getResistance() const
{
    return resistance;
}

double RCFilter::getCapacitance() const
{
    return capacitance;
}

double RCFilter::getTimeConstant() const
{
    return resistance * capacitance;
}

double RCFilter::getCapacitorVoltage() const
{
    return capacitor_voltage;
}

// dt = 0 changes nothing, which lets the circuit pass edits along while the clock is paused
void RCFilter::evaluate(double currentTime, double dt)
{
    (void)currentTime;

    if (dt > 0.0)
    {
        double inputVoltage = pins[0].getVoltage();

        capacitor_voltage = capacitor_voltage + (inputVoltage - capacitor_voltage) * (1.0 - exp(-dt / getTimeConstant()));
    }

    pins[1].setVoltage(capacitor_voltage);
}

void RCFilter::resetState()
{
    Component::resetState();
    capacitor_voltage = 0.0;
}

string RCFilter::describe() const
{
    return "RC Filter";
}

string RCFilter::typeName() const
{
    return "RC";
}

int RCFilter::getParameterCount() const
{
    return 2;
}

string RCFilter::getParameterName(int index) const
{
    if (index == 0)
    {
        return "R (ohm)";
    }

    return index == 1 ? "C (F)" : "";
}

double RCFilter::getParameter(int index) const
{
    if (index == 0)
    {
        return resistance;
    }

    return index == 1 ? capacitance : 0.0;
}

// Both values must be positive
bool RCFilter::setParameter(int index, double givenValue)
{
    if (givenValue <= 0.0)
    {
        return false;
    }

    if (index == 0)
    {
        resistance = givenValue;
        return true;
    }

    if (index == 1)
    {
        capacitance = givenValue;
        return true;
    }

    return false;
}
