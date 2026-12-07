#ifndef VOLTAGESOURCE_H
#define VOLTAGESOURCE_H

#include "Component.h"
#include <string>

using namespace std;

// Author: Arsheel Abbas (Member A)
class VoltageSource : public Component
{
    private:
        int waveform_type;
        double amplitude;
        double frequency;
        double offset;

    public:
        VoltageSource();
        VoltageSource(const string& givenName);
        VoltageSource(const string& givenName, int givenWaveform, double givenAmplitude, double givenFrequency, double givenOffset);
        int getWaveformType() const;
        double getAmplitude() const;
        double getFrequency() const;
        double getOffset() const;
        double valueAt(double givenTime) const;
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
