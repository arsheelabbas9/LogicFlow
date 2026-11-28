#ifndef PIN_H
#define PIN_H

#include "Constants.h"
#include <iostream>

using namespace std;

// One terminal of a component: it holds a voltage, above 2.5 V it reads as logic 1
class Pin
{
    private:
        int pin_index;
        int direction;
        double voltage;

    public:
        Pin();
        Pin(int givenIndex, int givenDirection);
        int getIndex() const;
        int getDirection() const;
        double getVoltage() const;
        void setVoltage(double givenVoltage);
        bool isHigh() const;
        bool isInput() const;
        bool isOutput() const;
        bool operator==(const Pin& otherPin) const;
        bool operator!=(const Pin& otherPin) const;
        friend ostream& operator<<(ostream& out, const Pin& pin);
};

#endif
