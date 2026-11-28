#ifndef INPUTSWITCH_H
#define INPUTSWITCH_H

#include "Component.h"
#include <string>

using namespace std;

// A circuit input the user clicks to flip between 0 and 1: one output pin, no inputs
class InputSwitch : public Component
{
    private:
        bool state;

    public:
        InputSwitch();
        InputSwitch(const string& givenName);
        InputSwitch(const string& givenName, bool givenState);
        bool getState() const;
        void setState(bool givenState);
        void toggle();
        bool isCircuitInput() const override;
        void evaluate(double currentTime, double dt) override;
        string describe() const override;
        string typeName() const override;
        int getParameterCount() const override;
        string getParameterName(int index) const override;
        double getParameter(int index) const override;
        bool setParameter(int index, double givenValue) override;
};

#endif
