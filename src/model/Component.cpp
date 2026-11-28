#include "Component.h"

using namespace std;

int Component::nextID = 1;
int Component::live_count = 0;

// Every component gets the next free id from the shared static counter
Component::Component() : Component("Unnamed")
{
}

Component::Component(const string& givenName) : id(nextID), name(givenName), num_pins(0), pos_x(0.0), pos_y(0.0)
{
    nextID++;
    live_count++;
}

Component::~Component()
{
    live_count--;
}

// Adds one pin at the next free index, inputs are added before the output
bool Component::addPin(int givenDirection)
{
    if (num_pins >= MAX_PINS)
    {
        return false;
    }

    pins[num_pins] = Pin(num_pins, givenDirection);
    num_pins++;
    return true;
}

int Component::getId() const
{
    return id;
}

string Component::getName() const
{
    return name;
}

// Only the Circuit calls this, after checking the name is free
void Component::setName(const string& givenName)
{
    name = givenName;
}

double Component::getX() const
{
    return pos_x;
}

double Component::getY() const
{
    return pos_y;
}

void Component::setPosition(double givenX, double givenY)
{
    pos_x = givenX;
    pos_y = givenY;
}

int Component::getNumPins() const
{
    return num_pins;
}

int Component::countInputPins() const
{
    int inputCount = 0;

    for (int i = 0; i < num_pins; i++)
    {
        if (pins[i].isInput())
        {
            inputCount++;
        }
    }

    return inputCount;
}

// The index of the output pin, or -1 for parts with no output such as an LED
int Component::getOutputSpot() const
{
    for (int i = 0; i < num_pins; i++)
    {
        if (pins[i].isOutput())
        {
            return i;
        }
    }

    return -1;
}

bool Component::hasOutput() const
{
    return getOutputSpot() >= 0;
}

Pin* Component::getPin(int spot)
{
    if (spot < 0 || spot >= num_pins)
    {
        return nullptr;
    }

    return &pins[spot];
}

const Pin* Component::getPin(int spot) const
{
    if (spot < 0 || spot >= num_pins)
    {
        return nullptr;
    }

    return &pins[spot];
}

// Inputs are numbered from 0 and are the first pins
bool Component::setInputVoltage(int inputNumber, double givenVoltage)
{
    if (inputNumber < 0 || inputNumber >= countInputPins())
    {
        return false;
    }

    pins[inputNumber].setVoltage(givenVoltage);
    return true;
}

double Component::getInputVoltage(int inputNumber) const
{
    if (inputNumber < 0 || inputNumber >= countInputPins())
    {
        return LOW_VOLTAGE;
    }

    return pins[inputNumber].getVoltage();
}

double Component::getOutputVoltage() const
{
    int outputSpot = getOutputSpot();

    if (outputSpot < 0)
    {
        return LOW_VOLTAGE;
    }

    return pins[outputSpot].getVoltage();
}

bool Component::isOutputHigh() const
{
    return getOutputVoltage() > THRESHOLD_VOLTAGE;
}

// Only InputSwitch says yes, so the circuit can find its inputs without checking types
bool Component::isCircuitInput() const
{
    return false;
}

// Only OutputLed says yes
bool Component::isCircuitOutput() const
{
    return false;
}

// Puts every pin back to 0 V, parts with memory (the RC filter) also forget it
void Component::resetState()
{
    for (int i = 0; i < num_pins; i++)
    {
        pins[i].setVoltage(LOW_VOLTAGE);
    }
}

// By default a part has nothing to edit
int Component::getParameterCount() const
{
    return 0;
}

string Component::getParameterName(int index) const
{
    (void)index;
    return "";
}

double Component::getParameter(int index) const
{
    (void)index;
    return 0.0;
}

bool Component::setParameter(int index, double givenValue)
{
    (void)index;
    (void)givenValue;
    return false;
}

int Component::getLiveCount()
{
    return live_count;
}

// Ids start again from 1, only allowed when no component is alive so two parts can never share an id
bool Component::resetIdCounter()
{
    if (live_count != 0)
    {
        return false;
    }

    nextID = 1;
    return true;
}

bool Component::operator==(const Component& otherComponent) const
{
    return id == otherComponent.id;
}

// Calls describe() through the base class, so each part prints its own type
ostream& operator<<(ostream& out, const Component& component)
{
    out << "[" << component.id << "] " << component.name << " " << component.describe();
    return out;
}
