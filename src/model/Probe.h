#ifndef PROBE_H
#define PROBE_H

#include "WireObserver.h"
#include <string>
#include <deque>
#include <iostream>

using namespace std;

class Wire;

// Records the voltage on one wire over time, for the waveform panel and CSV export
// Observer: it attaches itself to the wire and the wire calls onSignal() every time step
// Keeps the newest MAX_PROBE_SAMPLES samples, older ones drop off the front
class Probe : public WireObserver
{
    private:
        string name;
        Wire* watched_wire;
        int color_index;
        double sample_interval;
        deque<double> sample_times;
        deque<double> sample_voltages;

    public:
        Probe();
        Probe(const string& givenName, Wire* givenWire, int givenColorIndex);
        Probe(const Probe& otherProbe) = delete;
        Probe& operator=(const Probe& otherProbe) = delete;
        ~Probe() override;
        string getName() const;
        Wire* getWire() const;
        int getColorIndex() const;
        void setSampleInterval(double givenInterval);
        double getSampleInterval() const;
        void onSignal(double currentTime, double voltage) override;
        int getSampleCount() const;
        double getTime(int index) const;
        double getVoltage(int index) const;
        double getLatestVoltage() const;
        double getMaximum() const;
        double getMinimum() const;
        double getAverage() const;
        void clear();
        bool exportCSV(const string& fileName) const;
        friend ostream& operator<<(ostream& out, const Probe& probe);
};

#endif
