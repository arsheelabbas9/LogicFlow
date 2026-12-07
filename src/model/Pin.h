#ifndef PIN_H
#define PIN_H

#include "Constants.h"
#include <iostream>

using namespace std;

// Author: Arsheel Abbas (Member A)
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
        bool operator<(const Pin& otherPin) const;
        bool operator>(const Pin& otherPin) const;
        friend ostream& operator<<(ostream& out, const Pin& pin);
};

#endif
