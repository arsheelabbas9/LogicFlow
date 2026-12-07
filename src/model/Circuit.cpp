// Author: Arsheel Abbas (Member A)
#include "Circuit.h"
#include "Component.h"
#include "InputSwitch.h"
#include "OutputLed.h"
#include "Wire.h"
#include "Probe.h"
#include <cctype>

using namespace std;

Circuit::Circuit() : Circuit("Untitled")
{
}

Circuit::Circuit(const string& givenName) : name(givenName), last_error("")
{
}

Circuit::Circuit(const Circuit& otherCircuit) : name(otherCircuit.name), last_error("")
{
    copyFrom(otherCircuit);
}

Circuit& Circuit::operator=(const Circuit& otherCircuit)
{
    if (this != &otherCircuit)
    {
        clear();
        name = otherCircuit.name;
        copyFrom(otherCircuit);
    }

    return *this;
}

void Circuit::copyFrom(const Circuit& otherCircuit)
{
    for (const Component* part : otherCircuit.components)
    {
        components.push_back(part->clone());
    }

    for (const Wire* wire : otherCircuit.wires)
    {
        connect(findComponent(wire->getFromComponent()->getName()), findComponent(wire->getToComponent()->getName()), wire->getToPin());
    }

    for (const Probe* probe : otherCircuit.probes)
    {
        const Wire* oldWire = probe->getWire();

        addProbe(findWireInto(findComponent(oldWire->getToComponent()->getName()), oldWire->getToPin()));
    }
}

Circuit::~Circuit()
{
    clear();
}

string Circuit::getName() const
{
    return name;
}

void Circuit::setName(const string& givenName)
{
    name = givenName;
}

string Circuit::getLastError() const
{
    return last_error;
}

bool Circuit::isEmpty() const
{
    return components.empty();
}

bool Circuit::refuse(const string& reason)
{
    last_error = reason;
    return false;
}

bool Circuit::isValidName(const string& givenName)
{
    if (givenName.empty() || (int)givenName.length() > Constants::MAX_NAME_LENGTH)
    {
        return false;
    }

    for (size_t i = 0; i < givenName.length(); i++)
    {
        char letter = givenName[i];

        if (!isalnum((unsigned char)letter) && letter != '_')
        {
            return false;
        }
    }

    return true;
}

int Circuit::getComponentCount() const
{
    return (int)components.size();
}

Component* Circuit::getComponentAt(int spot) const
{
    if (spot < 0 || spot >= getComponentCount())
    {
        return nullptr;
    }

    return components[spot];
}

bool Circuit::addComponent(Component* extraComponent)
{
    if (extraComponent == nullptr)
    {
        return refuse("Cannot add a missing part.");
    }

    if (getComponentCount() >= Constants::MAX_COMPONENTS)
    {
        return refuse("A circuit holds at most " + to_string(Constants::MAX_COMPONENTS) + " parts.");
    }

    if (!isValidName(extraComponent->getName()))
    {
        return refuse("Names use letters, digits and _ only, up to " + to_string(Constants::MAX_NAME_LENGTH) + " characters.");
    }

    if (findComponent(extraComponent->getName()) != nullptr)
    {
        return refuse("A part named " + extraComponent->getName() + " already exists.");
    }

    if (extraComponent->isCircuitInput() && (int)getInputs().size() >= Constants::MAX_TRUTH_INPUTS)
    {
        return refuse("A circuit has at most " + to_string(Constants::MAX_TRUTH_INPUTS) + " switches.");
    }

    if (extraComponent->isCircuitOutput() && (int)getOutputs().size() >= Constants::MAX_TRUTH_OUTPUTS)
    {
        return refuse("A circuit has at most " + to_string(Constants::MAX_TRUTH_OUTPUTS) + " LEDs.");
    }

    components.push_back(extraComponent);
    return true;
}

bool Circuit::removeComponent(Component* givenComponent)
{
    int spot = -1;

    for (int i = 0; i < getComponentCount(); i++)
    {
        if (components[i] == givenComponent)
        {
            spot = i;
        }
    }

    if (spot < 0)
    {
        return refuse("That part is not in this circuit.");
    }

    for (int w = getWireCount() - 1; w >= 0; w--)
    {
        if (wires[w]->touches(givenComponent))
        {
            removeWire(wires[w]);
        }
    }

    delete givenComponent;
    components.erase(components.begin() + spot);
    return true;
}

bool Circuit::renameComponent(Component* givenComponent, const string& newName)
{
    if (givenComponent == nullptr)
    {
        return refuse("No part selected.");
    }

    if (!isValidName(newName))
    {
        return refuse("Names use letters, digits and _ only, up to " + to_string(Constants::MAX_NAME_LENGTH) + " characters.");
    }

    Component* sameName = findComponent(newName);

    if (sameName != nullptr && sameName != givenComponent)
    {
        return refuse("A part named " + newName + " already exists.");
    }

    givenComponent->setName(newName);
    return true;
}

string Circuit::suggestName(const string& prefix) const
{
    int number = 1;

    while (findComponent(prefix + to_string(number)) != nullptr)
    {
        number++;
    }

    return prefix + to_string(number);
}

Component* Circuit::findComponent(int givenId) const
{
    for (size_t i = 0; i < components.size(); i++)
    {
        if (components[i]->getId() == givenId)
        {
            return components[i];
        }
    }

    return nullptr;
}

Component* Circuit::findComponent(const string& givenName) const
{
    for (size_t i = 0; i < components.size(); i++)
    {
        if (components[i]->getName() == givenName)
        {
            return components[i];
        }
    }

    return nullptr;
}

Component* Circuit::operator[](int givenId) const
{
    return findComponent(givenId);
}

vector<InputSwitch*> Circuit::getInputs() const
{
    vector<InputSwitch*> inputs;

    for (size_t i = 0; i < components.size(); i++)
    {
        if (components[i]->isCircuitInput())
        {
            inputs.push_back(dynamic_cast<InputSwitch*>(components[i]));
        }
    }

    return inputs;
}

vector<OutputLed*> Circuit::getOutputs() const
{
    vector<OutputLed*> outputs;

    for (size_t i = 0; i < components.size(); i++)
    {
        if (components[i]->isCircuitOutput())
        {
            outputs.push_back(dynamic_cast<OutputLed*>(components[i]));
        }
    }

    return outputs;
}

bool Circuit::hasAnalogParts() const
{
    for (size_t i = 0; i < components.size(); i++)
    {
        string type = components[i]->typeName();

        if (type == "DC" || type == "SINE" || type == "DIVIDER" || type == "RC")
        {
            return true;
        }
    }

    return false;
}

int Circuit::getWireCount() const
{
    return (int)wires.size();
}

Wire* Circuit::getWireAt(int spot) const
{
    if (spot < 0 || spot >= getWireCount())
    {
        return nullptr;
    }

    return wires[spot];
}

Wire* Circuit::findWireInto(const Component* givenComponent, int givenPin) const
{
    for (size_t i = 0; i < wires.size(); i++)
    {
        if (wires[i]->endsAt(givenComponent, givenPin))
        {
            return wires[i];
        }
    }

    return nullptr;
}

bool Circuit::canReach(const Component* start, const Component* target, int depthLeft) const
{
    if (start == target)
    {
        return true;
    }

    if (depthLeft <= 0)
    {
        return false;
    }

    for (size_t i = 0; i < wires.size(); i++)
    {
        if (wires[i]->startsAt(start) && canReach(wires[i]->getToComponent(), target, depthLeft - 1))
        {
            return true;
        }
    }

    return false;
}

Wire* Circuit::connect(Component* fromComponent, Component* toComponent, int toPin)
{
    if (fromComponent == nullptr || toComponent == nullptr)
    {
        refuse("Cannot connect a missing part.");
        return nullptr;
    }

    if (fromComponent == toComponent)
    {
        refuse("A part cannot be wired to itself.");
        return nullptr;
    }

    if (!fromComponent->hasOutput())
    {
        refuse(fromComponent->getName() + " has no output to start a wire from.");
        return nullptr;
    }

    if (toComponent->countInputPins() == 0)
    {
        refuse(toComponent->getName() + " has no inputs, nothing can be wired into it.");
        return nullptr;
    }

    if (toPin < 0 || toPin >= toComponent->countInputPins())
    {
        refuse(toComponent->getName() + " has no input " + to_string(toPin) + ".");
        return nullptr;
    }

    if (findWireInto(toComponent, toPin) != nullptr)
    {
        refuse("Input " + to_string(toPin) + " of " + toComponent->getName() + " is already connected.");
        return nullptr;
    }

    if (canReach(toComponent, fromComponent, getComponentCount()))
    {
        refuse("That wire would make a feedback loop, which is not supported.");
        return nullptr;
    }

    if (getWireCount() >= Constants::MAX_WIRES)
    {
        refuse("A circuit holds at most " + to_string(Constants::MAX_WIRES) + " wires.");
        return nullptr;
    }

    Wire* newWire = new Wire(fromComponent, toComponent, toPin);

    wires.push_back(newWire);
    return newWire;
}

Wire* Circuit::connect(int fromId, int toId, int toPin)
{
    return connect(findComponent(fromId), findComponent(toId), toPin);
}

bool Circuit::removeWire(Wire* givenWire)
{
    for (size_t i = 0; i < wires.size(); i++)
    {
        if (wires[i] == givenWire)
        {
            deleteProbesOn(givenWire);
            givenWire->getToComponent()->setInputVoltage(givenWire->getToPin(), Constants::LOW_VOLTAGE);
            delete givenWire;
            wires.erase(wires.begin() + i);
            return true;
        }
    }

    return refuse("That wire is not in this circuit.");
}

int Circuit::getProbeCount() const
{
    return (int)probes.size();
}

Probe* Circuit::getProbeAt(int spot) const
{
    if (spot < 0 || spot >= getProbeCount())
    {
        return nullptr;
    }

    return probes[spot];
}

Probe* Circuit::findProbeOn(const Wire* givenWire) const
{
    for (size_t i = 0; i < probes.size(); i++)
    {
        if (probes[i]->getWire() == givenWire)
        {
            return probes[i];
        }
    }

    return nullptr;
}

Probe* Circuit::addProbe(Wire* givenWire)
{
    bool wireIsOurs = false;

    for (size_t i = 0; i < wires.size(); i++)
    {
        if (wires[i] == givenWire)
        {
            wireIsOurs = true;
        }
    }

    if (!wireIsOurs)
    {
        refuse("Probes go on wires of this circuit.");
        return nullptr;
    }

    if (findProbeOn(givenWire) != nullptr)
    {
        refuse("That wire already has a probe.");
        return nullptr;
    }

    if (getProbeCount() >= Constants::MAX_PROBES)
    {
        refuse("At most " + to_string(Constants::MAX_PROBES) + " probes at a time.");
        return nullptr;
    }

    int number = 1;
    bool nameTaken = true;

    while (nameTaken)
    {
        nameTaken = false;

        for (size_t i = 0; i < probes.size(); i++)
        {
            if (probes[i]->getName() == "P" + to_string(number))
            {
                nameTaken = true;
            }
        }

        if (nameTaken)
        {
            number++;
        }
    }

    Probe* newProbe = new Probe("P" + to_string(number), givenWire, (number - 1) % Constants::MAX_PROBES);

    probes.push_back(newProbe);
    return newProbe;
}

bool Circuit::removeProbe(Probe* givenProbe)
{
    for (size_t i = 0; i < probes.size(); i++)
    {
        if (probes[i] == givenProbe)
        {
            delete givenProbe;
            probes.erase(probes.begin() + i);
            return true;
        }
    }

    return refuse("That probe is not in this circuit.");
}

void Circuit::deleteProbesOn(const Wire* givenWire)
{
    for (int i = getProbeCount() - 1; i >= 0; i--)
    {
        if (probes[i]->getWire() == givenWire)
        {
            delete probes[i];
            probes.erase(probes.begin() + i);
        }
    }
}

void Circuit::setProbeInterval(double givenInterval)
{
    for (size_t i = 0; i < probes.size(); i++)
    {
        probes[i]->setSampleInterval(givenInterval);
    }
}

void Circuit::step(double currentTime, double dt)
{
    for (size_t i = 0; i < components.size(); i++)
    {
        components[i]->evaluate(currentTime, dt);
    }

    for (size_t i = 0; i < wires.size(); i++)
    {
        wires[i]->transfer(currentTime, true);
    }
}

void Circuit::propagate(double currentTime)
{
    for (int pass = 0; pass <= getComponentCount(); pass++)
    {
        for (size_t i = 0; i < components.size(); i++)
        {
            components[i]->evaluate(currentTime, 0.0);
        }

        for (size_t i = 0; i < wires.size(); i++)
        {
            wires[i]->transfer(currentTime, false);
        }
    }
}

void Circuit::settle()
{
    for (int pass = 0; pass <= getComponentCount(); pass++)
    {
        for (size_t i = 0; i < components.size(); i++)
        {
            components[i]->evaluate(0.0, Constants::SETTLE_TIME_STEP);
        }

        for (size_t i = 0; i < wires.size(); i++)
        {
            wires[i]->transfer(0.0, false);
        }
    }
}

void Circuit::resetState()
{
    for (size_t i = 0; i < components.size(); i++)
    {
        components[i]->resetState();
    }

    for (size_t i = 0; i < probes.size(); i++)
    {
        probes[i]->clear();
    }
}

void Circuit::clear()
{
    for (size_t i = 0; i < probes.size(); i++)
    {
        delete probes[i];
    }

    for (size_t i = 0; i < wires.size(); i++)
    {
        delete wires[i];
    }

    for (size_t i = 0; i < components.size(); i++)
    {
        delete components[i];
    }

    probes.clear();
    wires.clear();
    components.clear();
    last_error = "";
}
