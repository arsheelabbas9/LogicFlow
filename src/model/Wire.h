#ifndef WIRE_H
#define WIRE_H

#include <string>
#include <vector>
#include <iostream>

using namespace std;

class Component;
class WireObserver;

// Author: Arsheel Abbas (Member A)
class Wire
{
    private:
        Component* from_component;
        Component* to_component;
        int to_pin;
        vector<WireObserver*> observers;

    public:
        Wire();
        Wire(Component* givenFrom, Component* givenTo, int givenToPin);
        Wire(const Wire& otherWire) = delete;
        Wire& operator=(const Wire& otherWire) = delete;
        Component* getFromComponent() const;
        Component* getToComponent() const;
        int getToPin() const;
        double getVoltage() const;
        bool isValid() const;
        bool touches(const Component* givenComponent) const;
        bool startsAt(const Component* givenComponent) const;
        bool endsAt(const Component* givenComponent, int givenPin) const;
        void attach(WireObserver* observer);
        void detach(WireObserver* observer);
        int getObserverCount() const;
        void transfer(double currentTime, bool tellObservers);
        friend ostream& operator<<(ostream& out, const Wire& wire);
};

#endif
