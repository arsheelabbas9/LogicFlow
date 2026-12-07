#ifndef RCFILTER_H
#define RCFILTER_H

#include "Component.h"
#include <string>

using namespace std;

// Author: Rushan Ali (Member C)
class RCFilter : public Component
{
    private:
        double resistance;
        double capacitance;
        double capacitor_voltage;

    public:
        RCFilter();
        RCFilter(const string& givenName);
        RCFilter(const string& givenName, double givenResistance, double givenCapacitance);
        double getResistance() const;
        double getCapacitance() const;
        double getTimeConstant() const;
        double getCapacitorVoltage() const;
        void evaluate(double currentTime, double dt) override;
        void resetState() override;
        Component* clone() const override;
        string describe() const override;
        string typeName() const override;
        int getParameterCount() const override;
        string getParameterName(int index) const override;
        double getParameter(int index) const override;
        bool setParameter(int index, double givenValue) override;
};

#endif
