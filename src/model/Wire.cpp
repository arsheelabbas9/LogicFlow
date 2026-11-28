#include "Wire.h"
#include "Component.h"
#include "WireObserver.h"

using namespace std;

// An empty wire joins nothing, isValid() is false
Wire::Wire() : from_component(nullptr), to_component(nullptr), to_pin(0)
{
}

Wire::Wire(Component* givenFrom, Component* givenTo, int givenToPin)
    : from_component(givenFrom), to_component(givenTo), to_pin(givenToPin)
{
}

Component* Wire::getFromComponent() const
{
    return from_component;
}

Component* Wire::getToComponent() const
{
    return to_component;
}

int Wire::getToPin() const
{
    return to_pin;
}

// The voltage the wire is carrying right now: whatever the start component outputs
double Wire::getVoltage() const
{
    return from_component == nullptr ? 0.0 : from_component->getOutputVoltage();
}

// Good only when both ends exist, the start has an output and the end pin is a real input
bool Wire::isValid() const
{
    if (from_component == nullptr || to_component == nullptr || !from_component->hasOutput())
    {
        return false;
    }

    return to_pin >= 0 && to_pin < to_component->countInputPins();
}

bool Wire::touches(const Component* givenComponent) const
{
    return from_component == givenComponent || to_component == givenComponent;
}

bool Wire::startsAt(const Component* givenComponent) const
{
    return from_component == givenComponent;
}

bool Wire::endsAt(const Component* givenComponent, int givenPin) const
{
    return to_component == givenComponent && to_pin == givenPin;
}

void Wire::attach(WireObserver* observer)
{
    if (observer != nullptr)
    {
        observers.push_back(observer);
    }
}

void Wire::detach(WireObserver* observer)
{
    for (size_t i = 0; i < observers.size(); i++)
    {
        if (observers[i] == observer)
        {
            observers.erase(observers.begin() + i);
            return;
        }
    }
}

int Wire::getObserverCount() const
{
    return (int)observers.size();
}

// Copies the start voltage onto the end pin, then tells every observer what it carried
// The truth table and paused edits pass false so probes only record real time steps
void Wire::transfer(double currentTime, bool tellObservers)
{
    if (!isValid())
    {
        return;
    }

    double movedVoltage = from_component->getOutputVoltage();

    to_component->setInputVoltage(to_pin, movedVoltage);

    if (tellObservers)
    {
        for (size_t i = 0; i < observers.size(); i++)
        {
            observers[i]->onSignal(currentTime, movedVoltage);
        }
    }
}

ostream& operator<<(ostream& out, const Wire& wire)
{
    if (!wire.isValid())
    {
        out << "(unconnected wire)";
        return out;
    }

    out << wire.from_component->getName() << " -> " << wire.to_component->getName() << ".in" << wire.to_pin;
    return out;
}
