#ifndef VOLTAGEDIVIDER_H
#define VOLTAGEDIVIDER_H

#include "Component.h"
#include <string>

using namespace std;

// Author: Arsheel Abbas (Member A)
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
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
        int getParameterCount() const override;
        string getParameterName(int index) const override;
        double getParameter(int index) const override;
        bool setParameter(int index, double givenValue) override;
};

#endif
