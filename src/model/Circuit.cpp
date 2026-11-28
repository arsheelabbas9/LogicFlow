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

// Remembers why a change was refused, so every refusal is one line
bool Circuit::refuse(const string& reason)
{
    last_error = reason;
    return false;
}

// Names are saved in files split by spaces, so only letters, digits and _ are allowed
bool Circuit::isValidName(const string& givenName)
{
    if (givenName.empty() || (int)givenName.length() > MAX_NAME_LENGTH)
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

// ---------------- parts ----------------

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

// Takes ownership only when the part is accepted
bool Circuit::addComponent(Component* extraComponent)
{
    if (extraComponent == nullptr)
    {
        return refuse("Cannot add a missing part.");
    }

    if (getComponentCount() >= MAX_COMPONENTS)
    {
        return refuse("A circuit holds at most " + to_string(MAX_COMPONENTS) + " parts.");
    }

    if (!isValidName(extraComponent->getName()))
    {
        return refuse("Names use letters, digits and _ only, up to " + to_string(MAX_NAME_LENGTH) + " characters.");
    }

    if (findComponent(extraComponent->getName()) != nullptr)
    {
        return refuse("A part named " + extraComponent->getName() + " already exists.");
    }

    if (extraComponent->isCircuitInput() && (int)getInputs().size() >= MAX_TRUTH_INPUTS)
    {
        return refuse("A circuit has at most " + to_string(MAX_TRUTH_INPUTS) + " switches.");
    }

    if (extraComponent->isCircuitOutput() && (int)getOutputs().size() >= MAX_TRUTH_OUTPUTS)
    {
        return refuse("A circuit has at most " + to_string(MAX_TRUTH_OUTPUTS) + " LEDs.");
    }

    components.push_back(extraComponent);
    return true;
}

// Deletes the part and every wire touching it (and the probes on those wires)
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
        return refuse("Names use letters, digits and _ only, up to " + to_string(MAX_NAME_LENGTH) + " characters.");
    }

    Component* sameName = findComponent(newName);

    if (sameName != nullptr && sameName != givenComponent)
    {
        return refuse("A part named " + newName + " already exists.");
    }

    givenComponent->setName(newName);
    return true;
}

// The first free name of the form prefix1, prefix2 ...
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

// circuit[id] is a short way to write findComponent(id)
Component* Circuit::operator[](int givenId) const
{
    return findComponent(givenId);
}

// The switches in the order they were added, they are the truth table inputs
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

// The LEDs in the order they were added, they are the truth table outputs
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

// Analog parts are the ones whose output is not just 0 V or 5 V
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

// ---------------- wires ----------------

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

// True when a signal leaving start can arrive at target by following wires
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

// Checks every wiring rule from proposal 1.5 and gives back the new wire, or nullptr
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

    // A wire back into an earlier part would make a loop, latches are out of scope
    if (canReach(toComponent, fromComponent, getComponentCount()))
    {
        refuse("That wire would make a feedback loop, which is not supported.");
        return nullptr;
    }

    if (getWireCount() >= MAX_WIRES)
    {
        refuse("A circuit holds at most " + to_string(MAX_WIRES) + " wires.");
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

// The end pin of a removed wire goes back to 0 V, so the part reads a free input
bool Circuit::removeWire(Wire* givenWire)
{
    for (size_t i = 0; i < wires.size(); i++)
    {
        if (wires[i] == givenWire)
        {
            deleteProbesOn(givenWire);
            givenWire->getToComponent()->setInputVoltage(givenWire->getToPin(), LOW_VOLTAGE);
            delete givenWire;
            wires.erase(wires.begin() + i);
            return true;
        }
    }

    return refuse("That wire is not in this circuit.");
}

// ---------------- probes ----------------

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

// One probe per wire; probes are named P1, P2 ... and get the first free colour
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

    if (getProbeCount() >= MAX_PROBES)
    {
        refuse("At most " + to_string(MAX_PROBES) + " probes at a time.");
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

    Probe* newProbe = new Probe("P" + to_string(number), givenWire, (number - 1) % MAX_PROBES);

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

// ---------------- running ----------------

// One time step: every part works out its output, then every wire carries it on and tells its probes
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

// Passes an edit (a flipped switch, a new wire) through the circuit without moving time:
// dt = 0 so RC filters keep their charge, and probes are not told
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

// Steady state for truth tables: huge time steps let every RC filter reach its final value
// Repeating once per part is enough for a signal to cross the whole circuit because there are no loops
void Circuit::settle()
{
    for (int pass = 0; pass <= getComponentCount(); pass++)
    {
        for (size_t i = 0; i < components.size(); i++)
        {
            components[i]->evaluate(0.0, SETTLE_TIME_STEP);
        }

        for (size_t i = 0; i < wires.size(); i++)
        {
            wires[i]->transfer(0.0, false);
        }
    }
}

// Back to the start: every pin at 0 V, capacitors empty, probe recordings cleared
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

// Probes first (they point at wires), then wires (they point at parts), then the parts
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
