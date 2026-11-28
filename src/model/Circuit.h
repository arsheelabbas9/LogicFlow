#ifndef CIRCUIT_H
#define CIRCUIT_H

#include "Constants.h"
#include <string>
#include <vector>

using namespace std;

class Component;
class InputSwitch;
class OutputLed;
class Wire;
class Probe;

// A named circuit: parts joined by wires, with probes watching some wires
// Composition: it owns every component, wire and probe and deletes them, they cannot outlive it
// It never prints: a refused change returns false (or nullptr) and getLastError() says why
class Circuit
{
    private:
        string name;
        vector<Component*> components;
        vector<Wire*> wires;
        vector<Probe*> probes;
        string last_error;
        bool canReach(const Component* start, const Component* target, int depthLeft) const;
        bool refuse(const string& reason);
        void deleteProbesOn(const Wire* givenWire);

    public:
        Circuit();
        Circuit(const string& givenName);
        Circuit(const Circuit& otherCircuit) = delete;
        Circuit& operator=(const Circuit& otherCircuit) = delete;
        ~Circuit();

        string getName() const;
        void setName(const string& givenName);
        string getLastError() const;
        bool isEmpty() const;
        static bool isValidName(const string& givenName);

        // Parts
        int getComponentCount() const;
        Component* getComponentAt(int spot) const;
        bool addComponent(Component* extraComponent);
        bool removeComponent(Component* givenComponent);
        bool renameComponent(Component* givenComponent, const string& newName);
        string suggestName(const string& prefix) const;
        Component* findComponent(int givenId) const;
        Component* findComponent(const string& givenName) const;
        Component* operator[](int givenId) const;
        vector<InputSwitch*> getInputs() const;
        vector<OutputLed*> getOutputs() const;
        bool hasAnalogParts() const;

        // Wires
        int getWireCount() const;
        Wire* getWireAt(int spot) const;
        Wire* connect(Component* fromComponent, Component* toComponent, int toPin);
        Wire* connect(int fromId, int toId, int toPin);
        bool removeWire(Wire* givenWire);
        Wire* findWireInto(const Component* givenComponent, int givenPin) const;

        // Probes
        int getProbeCount() const;
        Probe* getProbeAt(int spot) const;
        Probe* addProbe(Wire* givenWire);
        bool removeProbe(Probe* givenProbe);
        Probe* findProbeOn(const Wire* givenWire) const;
        void setProbeInterval(double givenInterval);

        // Running
        void step(double currentTime, double dt);
        void propagate(double currentTime);
        void settle();
        void resetState();
        void clear();
};

#endif
