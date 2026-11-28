#include "Probe.h"
#include "Wire.h"
#include "Constants.h"
#include <fstream>

using namespace std;

Probe::Probe() : name("P"), watched_wire(nullptr), color_index(0), sample_interval(0.0)
{
}

// Attaches itself to the wire straight away
Probe::Probe(const string& givenName, Wire* givenWire, int givenColorIndex)
    : name(givenName), watched_wire(givenWire), color_index(givenColorIndex), sample_interval(0.0)
{
    if (watched_wire != nullptr)
    {
        watched_wire->attach(this);
    }
}

// Detaches so the wire never calls a deleted probe
Probe::~Probe()
{
    if (watched_wire != nullptr)
    {
        watched_wire->detach(this);
    }
}

string Probe::getName() const
{
    return name;
}

Wire* Probe::getWire() const
{
    return watched_wire;
}

int Probe::getColorIndex() const
{
    return color_index;
}

// Samples closer together than this are skipped, so a long window still fits in the buffer
void Probe::setSampleInterval(double givenInterval)
{
    sample_interval = givenInterval < 0.0 ? 0.0 : givenInterval;
}

double Probe::getSampleInterval() const
{
    return sample_interval;
}

// Called by the wire, time going backwards means the simulation was reset
void Probe::onSignal(double currentTime, double voltage)
{
    if (!sample_times.empty())
    {
        if (currentTime < sample_times.back())
        {
            clear();
        }
        else if (currentTime - sample_times.back() < sample_interval)
        {
            return;
        }
    }

    sample_times.push_back(currentTime);
    sample_voltages.push_back(voltage);

    if ((int)sample_times.size() > MAX_PROBE_SAMPLES)
    {
        sample_times.pop_front();
        sample_voltages.pop_front();
    }
}

int Probe::getSampleCount() const
{
    return (int)sample_times.size();
}

double Probe::getTime(int index) const
{
    if (index < 0 || index >= getSampleCount())
    {
        return 0.0;
    }

    return sample_times[index];
}

double Probe::getVoltage(int index) const
{
    if (index < 0 || index >= getSampleCount())
    {
        return 0.0;
    }

    return sample_voltages[index];
}

double Probe::getLatestVoltage() const
{
    return sample_voltages.empty() ? 0.0 : sample_voltages.back();
}

double Probe::getMaximum() const
{
    if (sample_voltages.empty())
    {
        return 0.0;
    }

    double highest = sample_voltages[0];

    for (size_t i = 1; i < sample_voltages.size(); i++)
    {
        if (sample_voltages[i] > highest)
        {
            highest = sample_voltages[i];
        }
    }

    return highest;
}

double Probe::getMinimum() const
{
    if (sample_voltages.empty())
    {
        return 0.0;
    }

    double lowest = sample_voltages[0];

    for (size_t i = 1; i < sample_voltages.size(); i++)
    {
        if (sample_voltages[i] < lowest)
        {
            lowest = sample_voltages[i];
        }
    }

    return lowest;
}

double Probe::getAverage() const
{
    if (sample_voltages.empty())
    {
        return 0.0;
    }

    double total = 0.0;

    for (size_t i = 0; i < sample_voltages.size(); i++)
    {
        total = total + sample_voltages[i];
    }

    return total / sample_voltages.size();
}

void Probe::clear()
{
    sample_times.clear();
    sample_voltages.clear();
}

// One row per sample: time in seconds, then voltage
bool Probe::exportCSV(const string& fileName) const
{
    ofstream outFile(fileName.c_str());

    if (!outFile.is_open())
    {
        return false;
    }

    outFile << "time_s," << name << "_V" << endl;

    for (int i = 0; i < getSampleCount(); i++)
    {
        outFile << sample_times[i] << "," << sample_voltages[i] << endl;
    }

    return true;
}

ostream& operator<<(ostream& out, const Probe& probe)
{
    out << probe.name << ": " << probe.getSampleCount() << " samples, max " << probe.getMaximum() << " V, min " << probe.getMinimum() << " V, avg " << probe.getAverage() << " V";
    return out;
}
