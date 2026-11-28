#include "ComponentFactory.h"
#include "Constants.h"
#include "InputSwitch.h"
#include "OutputLed.h"
#include "VoltageSource.h"
#include "VoltageDivider.h"
#include "RCFilter.h"
#include "AndGate.h"
#include "OrGate.h"
#include "NotGate.h"
#include "XorGate.h"
#include "NandGate.h"
#include "NorGate.h"
#include "XnorGate.h"

using namespace std;

// Builds a part from the word used in saved files, nullptr when the word is unknown
// "INPUT" is the interim demo's word for a switch, so old files still load
Component* ComponentFactory::create(const string& typeWord, const string& givenName)
{
    if (typeWord == "SWITCH" || typeWord == "INPUT")
    {
        return new InputSwitch(givenName);
    }
    else if (typeWord == "LED")
    {
        return new OutputLed(givenName);
    }
    else if (typeWord == "CLOCK")
    {
        return new VoltageSource(givenName, WAVE_SQUARE, HIGH_VOLTAGE, 1.0, 0.0);
    }
    else if (typeWord == "DC")
    {
        return new VoltageSource(givenName, WAVE_DC, 0.0, 1.0, HIGH_VOLTAGE);
    }
    else if (typeWord == "SINE")
    {
        return new VoltageSource(givenName, WAVE_SINE, 2.5, 1.0, 2.5);
    }
    else if (typeWord == "AND")
    {
        return new AndGate(givenName);
    }
    else if (typeWord == "OR")
    {
        return new OrGate(givenName);
    }
    else if (typeWord == "NOT")
    {
        return new NotGate(givenName);
    }
    else if (typeWord == "XOR")
    {
        return new XorGate(givenName);
    }
    else if (typeWord == "NAND")
    {
        return new NandGate(givenName);
    }
    else if (typeWord == "NOR")
    {
        return new NorGate(givenName);
    }
    else if (typeWord == "XNOR")
    {
        return new XnorGate(givenName);
    }
    else if (typeWord == "DIVIDER")
    {
        return new VoltageDivider(givenName);
    }
    else if (typeWord == "RC")
    {
        // R = 100 kohm and C = 5 uF give RC = 0.5 s, slow enough to watch at normal speed
        return new RCFilter(givenName, 100000.0, 0.000005);
    }

    return nullptr;
}

Component* ComponentFactory::create(const PartInfo& info, const string& givenName)
{
    return create(info.type_word, givenName);
}

// Everything the palette shows, in palette order
const vector<PartInfo>& ComponentFactory::catalog()
{
    static const vector<PartInfo> parts = {
        {"SWITCH", "Switch", "Inputs", "SW"},
        {"CLOCK", "Clock", "Inputs", "CLK"},
        {"DC", "DC Source", "Inputs", "V"},
        {"SINE", "Sine Source", "Inputs", "SIN"},
        {"AND", "AND", "Gates", "AND"},
        {"OR", "OR", "Gates", "OR"},
        {"NOT", "NOT", "Gates", "NOT"},
        {"XOR", "XOR", "Gates", "XOR"},
        {"NAND", "NAND", "Gates", "NAND"},
        {"NOR", "NOR", "Gates", "NOR"},
        {"XNOR", "XNOR", "Gates", "XNOR"},
        {"DIVIDER", "Divider", "Analog", "DIV"},
        {"RC", "RC Filter", "Analog", "RC"},
        {"LED", "LED", "Outputs", "LED"}};

    return parts;
}

const PartInfo* ComponentFactory::findInfo(const string& typeWord)
{
    const vector<PartInfo>& parts = catalog();

    for (size_t i = 0; i < parts.size(); i++)
    {
        if (parts[i].type_word == typeWord)
        {
            return &parts[i];
        }
    }

    return nullptr;
}
