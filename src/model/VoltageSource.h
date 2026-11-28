#ifndef VOLTAGESOURCE_H
#define VOLTAGESOURCE_H

#include "Component.h"
#include <string>

using namespace std;

// A signal source with one output pin: DC level, square wave (a clock) or sine wave
// Square: offset + amplitude for the first half of each period, offset for the second half
// Sine:   offset + amplitude * sin(2 pi f t)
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
        string describe() const override;
        string typeName() const override;
        int getParameterCount() const override;
        string getParameterName(int index) const override;
        double getParameter(int index) const override;
        bool setParameter(int index, double givenValue) override;
};

#endif
