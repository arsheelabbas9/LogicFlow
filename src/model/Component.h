#ifndef COMPONENT_H
#define COMPONENT_H

#include "Pin.h"
#include "Constants.h"
#include <string>
#include <iostream>

using namespace std;

// Abstract base of every part on the schematic: an id, a name, its pins and where it sits
// Composition: the pins are held by value and die with the component
// Inputs come first, the output pin (if any) is always the last pin
class Component
{
    protected:
        int id;
        string name;
        Pin pins[MAX_PINS];
        int num_pins;
        double pos_x;
        double pos_y;
        static int nextID;
        static int live_count;
        bool addPin(int givenDirection);

    public:
        Component();
        Component(const string& givenName);
        Component(const Component& otherComponent) = delete;
        Component& operator=(const Component& otherComponent) = delete;
        virtual ~Component();

        int getId() const;
        string getName() const;
        void setName(const string& givenName);
        double getX() const;
        double getY() const;
        void setPosition(double givenX, double givenY);

        int getNumPins() const;
        int countInputPins() const;
        int getOutputSpot() const;
        bool hasOutput() const;
        Pin* getPin(int spot);
        const Pin* getPin(int spot) const;
        bool setInputVoltage(int inputNumber, double givenVoltage);
        double getInputVoltage(int inputNumber) const;
        virtual double getOutputVoltage() const;
        bool isOutputHigh() const;

        virtual bool isCircuitInput() const;
        virtual bool isCircuitOutput() const;
        virtual void evaluate(double currentTime, double dt) = 0;
        virtual void resetState();
        virtual string describe() const = 0;
        virtual string typeName() const = 0;

        // Editable values such as resistance, shown by the properties panel and saved in files
        virtual int getParameterCount() const;
        virtual string getParameterName(int index) const;
        virtual double getParameter(int index) const;
        virtual bool setParameter(int index, double givenValue);

        static int getLiveCount();
        static bool resetIdCounter();
        bool operator==(const Component& otherComponent) const;
        friend ostream& operator<<(ostream& out, const Component& component);
};

#endif
