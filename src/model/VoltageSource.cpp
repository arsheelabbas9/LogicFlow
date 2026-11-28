#include "VoltageSource.h"
#include <cmath>

using namespace std;

// A plain source is 5 V DC
VoltageSource::VoltageSource() : VoltageSource("V", WAVE_DC, 0.0, 1.0, HIGH_VOLTAGE)
{
}

VoltageSource::VoltageSource(const string& givenName) : VoltageSource(givenName, WAVE_DC, 0.0, 1.0, HIGH_VOLTAGE)
{
}

VoltageSource::VoltageSource(const string& givenName, int givenWaveform, double givenAmplitude, double givenFrequency, double givenOffset)
    : Component(givenName), waveform_type(givenWaveform), amplitude(givenAmplitude), frequency(givenFrequency), offset(givenOffset)
{
    if (waveform_type != WAVE_SQUARE && waveform_type != WAVE_SINE)
    {
        waveform_type = WAVE_DC;
    }

    if (frequency <= 0.0)
    {
        frequency = 1.0;
    }

    addPin(PIN_OUTPUT);
}

int VoltageSource::getWaveformType() const
{
    return waveform_type;
}

double VoltageSource::getAmplitude() const
{
    return amplitude;
}

double VoltageSource::getFrequency() const
{
    return frequency;
}

double VoltageSource::getOffset() const
{
    return offset;
}

// The voltage at any moment, worked out from the waveform
double VoltageSource::valueAt(double givenTime) const
{
    if (waveform_type == WAVE_SQUARE)
    {
        double cycles = givenTime * frequency;
        double phase = cycles - floor(cycles);

        return phase < 0.5 ? offset + amplitude : offset;
    }

    if (waveform_type == WAVE_SINE)
    {
        return offset + amplitude * sin(2.0 * PI_VALUE * frequency * givenTime);
    }

    return offset;
}

void VoltageSource::evaluate(double currentTime, double dt)
{
    (void)dt;
    pins[0].setVoltage(valueAt(currentTime));
}

string VoltageSource::describe() const
{
    if (waveform_type == WAVE_SQUARE)
    {
        return "Clock (square wave)";
    }

    if (waveform_type == WAVE_SINE)
    {
        return "Sine source";
    }

    return "DC source";
}

// Each waveform has its own word in saved files, so the factory can rebuild the right one
string VoltageSource::typeName() const
{
    if (waveform_type == WAVE_SQUARE)
    {
        return "CLOCK";
    }

    if (waveform_type == WAVE_SINE)
    {
        return "SINE";
    }

    return "DC";
}

// DC has only its level, the waves have frequency, amplitude and offset
int VoltageSource::getParameterCount() const
{
    return waveform_type == WAVE_DC ? 1 : 3;
}

string VoltageSource::getParameterName(int index) const
{
    if (waveform_type == WAVE_DC)
    {
        return index == 0 ? "Level (V)" : "";
    }

    if (index == 0)
    {
        return "Frequency (Hz)";
    }

    if (index == 1)
    {
        return "Amplitude (V)";
    }

    return index == 2 ? "Offset (V)" : "";
}

double VoltageSource::getParameter(int index) const
{
    if (waveform_type == WAVE_DC)
    {
        return index == 0 ? offset : 0.0;
    }

    if (index == 0)
    {
        return frequency;
    }

    if (index == 1)
    {
        return amplitude;
    }

    return index == 2 ? offset : 0.0;
}

// Frequency must be positive and below 1 MHz, voltages must stay within +-1000 V
bool VoltageSource::setParameter(int index, double givenValue)
{
    if (givenValue < -1000.0 || givenValue > 1000.0)
    {
        return false;
    }

    if (waveform_type == WAVE_DC)
    {
        if (index != 0)
        {
            return false;
        }

        offset = givenValue;
        return true;
    }

    if (index == 0)
    {
        if (givenValue <= 0.0)
        {
            return false;
        }

        frequency = givenValue;
        return true;
    }

    if (index == 1)
    {
        amplitude = givenValue;
        return true;
    }

    if (index == 2)
    {
        offset = givenValue;
        return true;
    }

    return false;
}
