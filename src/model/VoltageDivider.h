#ifndef VOLTAGEDIVIDER_H
#define VOLTAGEDIVIDER_H

#include "Component.h"
#include <string>

using namespace std;

// Two resistors in series: output = input * R2 / (R1 + R2)
class VoltageDivider : public Component
{
    private:
        double resistance_1;
        double resistance_2;

    public:
        VoltageDivider();
        VoltageDivider(const string& givenName);
        VoltageDivider(const string& givenName, double givenR1, double givenR2);
        double getResistance1() const;
        double getResistance2() const;
        double getRatio() const;
        void evaluate(double currentTime, double dt) override;
        string describe() const override;
        string typeName() const override;
        int getParameterCount() const override;
        string getParameterName(int index) const override;
        double getParameter(int index) const override;
        bool setParameter(int index, double givenValue) override;
};

#endif
