#include <iostream>
#include <fstream>
#include <cmath>
#include <string>
#include "Constants.h"
#include "Component.h"
#include "InputSwitch.h"
#include "OutputLed.h"
#include "VoltageSource.h"
#include "VoltageDivider.h"
#include "RCFilter.h"
#include "AndGate.h"
#include "NotGate.h"
#include "NandGate.h"
#include "Wire.h"
#include "Probe.h"
#include "Circuit.h"
#include "ComponentFactory.h"
#include "SimulationEngine.h"
#include "TruthTableGenerator.h"
#include "CircuitFile.h"
#include "CircuitHistory.h"

using namespace std;

int passCount = 0;
int failCount = 0;

// Author: Arsheel Abbas (Member A)
void check(const string& description, bool condition)
{
    if (condition)
    {
        passCount++;
    }
    else
    {
        failCount++;
        cout << "FAIL: " << description << endl;
    }
}

// Author: Arsheel Abbas (Member A)
void checkNear(const string& description, double actual, double expected, double tolerance)
{
    bool close = fabs(actual - expected) <= tolerance;

    check(description + " (got " + to_string(actual) + ", expected " + to_string(expected) + ")", close);
}

// Author: Arsheel Abbas (Member A)
Component* add(Circuit& circuit, const string& typeWord, const string& name)
{
    Component* part = ComponentFactory::create(typeWord, name);

    circuit.addComponent(part);
    return part;
}

// Author: Hatim Shabbir (Member B)
void testGates()
{
    const string words[] = {"AND", "OR", "XOR", "NAND", "NOR", "XNOR"};
    const int answers[6][4] = {{0, 0, 0, 1}, {0, 1, 1, 1}, {0, 1, 1, 0}, {1, 1, 1, 0}, {1, 0, 0, 0}, {1, 0, 0, 1}};

    for (int g = 0; g < 6; g++)
    {
        Circuit circuit;
        add(circuit, "SWITCH", "A");
        add(circuit, "SWITCH", "B");
        add(circuit, words[g], "G");
        add(circuit, "LED", "Y");
        circuit.connect(circuit.findComponent("A"), circuit.findComponent("G"), 0);
        circuit.connect(circuit.findComponent("B"), circuit.findComponent("G"), 1);
        circuit.connect(circuit.findComponent("G"), circuit.findComponent("Y"), 0);
        TruthTableGenerator table(&circuit);

        check(words[g] + " table generates", table.generate());

        for (int row = 0; row < 4; row++)
        {
            check(words[g] + " row " + to_string(row), table.getValue(row, 2) == answers[g][row]);
        }
    }

    Circuit notCircuit;
    add(notCircuit, "SWITCH", "A");
    add(notCircuit, "NOT", "N");
    add(notCircuit, "LED", "Y");
    notCircuit.connect(notCircuit.findComponent("A"), notCircuit.findComponent("N"), 0);
    notCircuit.connect(notCircuit.findComponent("N"), notCircuit.findComponent("Y"), 0);
    TruthTableGenerator notTable(&notCircuit);
    notTable.generate();
    check("NOT gives 1 then 0", notTable.getValue(0, 1) == 1 && notTable.getValue(1, 1) == 0);

    NandGate nand("N1");
    AndGate* asAnd = &nand;
    check("NAND is an AND underneath (inheritance)", asAnd->typeName() == "NAND" && !asAnd->compute(true, true));
}

// Author: Hatim Shabbir (Member B)
void testOldFileAndFullAdder()
{
    string oldFile =
        "LOGICFLOW\nNAME FullAdder\nPART INPUT A\nPART INPUT B\nPART INPUT Cin\nPART XOR AxorB\nPART XOR Sum\n"
        "PART AND AandB\nPART AND XandC\nPART OR Cout\nWIRE A AxorB 0\nWIRE B AxorB 1\nWIRE AxorB Sum 0\nWIRE Cin Sum 1\n"
        "WIRE A AandB 0\nWIRE B AandB 1\nWIRE AxorB XandC 0\nWIRE Cin XandC 1\nWIRE AandB Cout 0\nWIRE XandC Cout 1\n"
        "OUTPUT Sum\nOUTPUT Cout\nEND\n";
    Circuit circuit;
    CircuitFile reader;

    check("Interim demo file loads", reader.fromText(oldFile, circuit));
    check("OUTPUT lines became 2 LEDs", circuit.getOutputs().size() == 2);
    check("Parts were laid out (Cout is right of A)", circuit.findComponent("Cout")->getX() > circuit.findComponent("A")->getX());

    TruthTableGenerator table(&circuit);
    table.generate();
    bool adderIsRight = table.getRowCount() == 8;

    for (int row = 0; row < table.getRowCount(); row++)
    {
        int bitTotal = table.getValue(row, 0) + table.getValue(row, 1) + table.getValue(row, 2);

        if (table.getValue(row, 3) != bitTotal % 2 || table.getValue(row, 4) != bitTotal / 2)
        {
            adderIsRight = false;
        }
    }

    check("Full adder truth table is right for all 8 rows", adderIsRight);
    check("CSV has a header and 8 rows", table.toCSV().find("A,B,Cin,SumL1,CoutL1") == 0);
}

// Author: Arsheel Abbas (Member A)
void testWiringRules()
{
    Circuit circuit;
    Component* a = add(circuit, "SWITCH", "A");
    Component* g = add(circuit, "AND", "G");
    Component* n = add(circuit, "NOT", "N");
    Component* led = add(circuit, "LED", "L");

    Component* duplicate = ComponentFactory::create("OR", "G");
    check("Duplicate name refused", !circuit.addComponent(duplicate));
    delete duplicate;
    check("Name with a space refused", !Circuit::isValidName("my gate"));
    check("Good wire accepted", circuit.connect(a, g, 0) != nullptr);
    check("Second wire into the same input refused", circuit.connect(a, g, 0) == nullptr);
    check("Reason names the input", circuit.getLastError().find("already connected") != string::npos);
    check("Wire into a switch refused", circuit.connect(g, a, 0) == nullptr);
    check("Wire out of an LED refused", circuit.connect(led, g, 1) == nullptr);
    check("Wire to itself refused", circuit.connect(g, g, 1) == nullptr);
    check("Bad input number refused", circuit.connect(a, n, 1) == nullptr);
    circuit.connect(g, n, 0);
    check("Feedback loop refused", circuit.connect(n, g, 1) == nullptr && circuit.getLastError().find("loop") != string::npos);
    check("suggestName skips used names", circuit.suggestName("SW") == "SW1");
    check("Rename to a taken name refused", !circuit.renameComponent(n, "G"));
    check("Rename to a free name works", circuit.renameComponent(n, "Inv") && circuit.findComponent("Inv") == n);
    check("operator[] finds by id", circuit[g->getId()] == g);

    Wire* probed = circuit.findWireInto(g, 0);
    check("Probe added", circuit.addProbe(probed) != nullptr);
    check("Second probe on the same wire refused", circuit.addProbe(probed) == nullptr);
    check("Removing G removes its 2 wires and the probe", circuit.removeComponent(g) && circuit.getWireCount() == 0 && circuit.getProbeCount() == 0);
}

// Author: Rushan Ali (Member C)
void testAnalog()
{
    Circuit circuit;
    VoltageSource* source = new VoltageSource("V1", Constants::WAVE_DC, 0.0, 1.0, 10.0);
    VoltageDivider* divider = new VoltageDivider("Div", 1000.0, 1000.0);
    circuit.addComponent(source);
    circuit.addComponent(divider);
    circuit.connect(source, divider, 0);
    circuit.propagate(0.0);
    checkNear("10 V into 1k/1k divider gives 5 V", divider->getOutputVoltage(), 5.0, 0.0001);

    Circuit rcCircuit;
    VoltageSource* five = new VoltageSource("V1", Constants::WAVE_DC, 0.0, 1.0, 5.0);
    RCFilter* filter = new RCFilter("RC1", 1000.0, 0.000001);
    rcCircuit.addComponent(five);
    rcCircuit.addComponent(filter);
    Wire* rcWire = rcCircuit.connect(five, filter, 0);
    Probe* probe = rcCircuit.addProbe(rcWire);
    Wire* outWire = nullptr;
    OutputLed* led = new OutputLed("L");
    rcCircuit.addComponent(led);
    outWire = rcCircuit.connect(filter, led, 0);
    Probe* outProbe = rcCircuit.addProbe(outWire);

    SimulationEngine* engine = SimulationEngine::getInstance();
    engine->setCircuit(&rcCircuit);
    engine->setTimeStep(0.00001);
    engine->setSpeed(1.0);
    engine->start();
    engine->reset();

    while (engine->getCurrentTime() < 0.001 - 1e-12)
    {
        engine->stepOnce();
    }

    checkNear("RC output at 1 ms is about 3.16 V", filter->getOutputVoltage(), 3.16, 0.05);
    int stepsDone = engine->advance(0.004);
    check("advance(4 ms) at speed 1 runs 400 steps", stepsDone == 400);
    checkNear("RC output at 5 ms is about 4.97 V", filter->getOutputVoltage(), 4.97, 0.05);
    check("Probe recorded every step", probe->getSampleCount() == 500);
    checkNear("Input probe max is 5 V", probe->getMaximum(), 5.0, 0.0001);
    checkNear("Output probe max is the final value", outProbe->getMaximum(), filter->getOutputVoltage(), 0.01);
    check("LED is lit above 2.5 V", led->isLit());

    engine->pause();
    check("Paused engine does not move", engine->advance(1.0) == 0);
    engine->start();
    engine->setSpeed(0.01);
    check("Speed 0.01 runs 10 steps in 10 ms real time", engine->advance(0.01) == 10);
    engine->reset();
    check("Reset clears the probe and the time", probe->getSampleCount() == 0 && engine->getCurrentTime() == 0.0);
    checkNear("Reset empties the capacitor", filter->getCapacitorVoltage(), 0.0, 0.0);

    Circuit squareCircuit;
    VoltageSource* clock = new VoltageSource("CLK", Constants::WAVE_SQUARE, 5.0, 100.0, 0.0);
    RCFilter* squareFilter = new RCFilter("RC", 1000.0, 0.000001);
    squareCircuit.addComponent(clock);
    squareCircuit.addComponent(squareFilter);
    squareCircuit.connect(clock, squareFilter, 0);
    engine->setCircuit(&squareCircuit);
    engine->setSpeed(1.0);
    engine->reset();

    while (engine->getCurrentTime() < 0.0049)
    {
        engine->stepOnce();
    }

    checkNear("Square into RC nearly full by the end of the high half", squareFilter->getOutputVoltage(), 4.97, 0.06);

    while (engine->getCurrentTime() < 0.0099)
    {
        engine->stepOnce();
    }

    checkNear("Square into RC nearly empty by the end of the low half", squareFilter->getOutputVoltage(), 0.03, 0.1);
    engine->setCircuit(nullptr);
    SimulationEngine::destroyInstance();
}

// Author: Arsheel Abbas (Member A)
void testFilesAndHistory()
{
    Circuit circuit("RoundTrip");
    Component* sw = add(circuit, "SWITCH", "A");
    Component* rc = add(circuit, "RC", "RC1");
    Component* led = add(circuit, "LED", "Out");
    sw->setPosition(40, 60);
    rc->setPosition(240, 60);
    rc->setParameter(0, 4700.0);
    dynamic_cast<InputSwitch*>(sw)->setState(true);
    Wire* firstWire = circuit.connect(sw, rc, 0);
    circuit.connect(rc, led, 0);
    circuit.addProbe(firstWire);

    CircuitFile writer("model_test_roundtrip.lfc");
    check("Save works", writer.save(circuit));

    Circuit loaded;
    CircuitFile reader("model_test_roundtrip.lfc");
    check("Load works", reader.load(loaded));
    Component* loadedRc = loaded.findComponent("RC1");
    check("Name, parts, wires and probe survive", loaded.getName() == "RoundTrip" && loaded.getComponentCount() == 3 && loaded.getWireCount() == 2 && loaded.getProbeCount() == 1);
    check("Position survives", loadedRc != nullptr && loadedRc->getX() == 240.0 && loadedRc->getY() == 60.0);
    checkNear("Parameter survives", loadedRc->getParameter(0), 4700.0, 0.001);
    check("Switch state survives", dynamic_cast<InputSwitch*>(loaded.findComponent("A"))->getState());
    remove("model_test_roundtrip.lfc");

    CircuitFile badReader;
    string before = CircuitFile::toText(loaded);
    check("Bad file refused", !badReader.fromText("LOGICFLOW 2\nPART BANANA X 0 0\nEND\n", loaded));
    check("Bad file reason has the line number", badReader.getLastError().find("Line 2") == 0);
    check("Bad file leaves the circuit untouched", CircuitFile::toText(loaded) == before);
    check("Negative resistance in a file refused", !badReader.fromText("LOGICFLOW 2\nPART RC R 0 0 -5 1\nEND\n", loaded));

    CircuitHistory history;
    history.record(loaded);
    loaded.removeComponent(loaded.findComponent("Out"));
    check("After delete there are 2 parts", loaded.getComponentCount() == 2);
    check("Undo brings the LED back", history.undo(loaded) && loaded.getComponentCount() == 3 && loaded.findComponent("Out") != nullptr);
    check("Redo deletes it again", history.redo(loaded) && loaded.getComponentCount() == 2);
    check("Nothing left to redo", !history.canRedo());
}

// Author: Arsheel Abbas (Member A)
void testCopying()
{
    Circuit original("Original");
    Component* a = add(original, "SWITCH", "A");
    Component* b = add(original, "SWITCH", "B");
    Component* gate = add(original, "NAND", "G");
    Component* led = add(original, "LED", "Y");
    original.connect(a, gate, 0);
    original.connect(b, gate, 1);
    Wire* out = original.connect(gate, led, 0);
    original.addProbe(out);

    Component* copyOfGate = gate->clone();
    check("clone() keeps the real type (NAND)", copyOfGate->typeName() == "NAND" && copyOfGate->getId() != gate->getId());
    check("clone() keeps the name and pins", copyOfGate->getName() == "G" && copyOfGate->getNumPins() == 3);
    delete copyOfGate;

    Circuit copy(original);
    check("Copy has the same parts, wires and probes", copy.getComponentCount() == 4 && copy.getWireCount() == 3 && copy.getProbeCount() == 1);
    check("Copy parts are new objects", copy.findComponent("G") != gate);
    dynamic_cast<InputSwitch*>(copy.findComponent("A"))->setState(true);
    dynamic_cast<InputSwitch*>(copy.findComponent("B"))->setState(true);
    copy.propagate(0.0);
    original.propagate(0.0);
    check("Changing the copy does not change the original", !dynamic_cast<OutputLed*>(copy.findComponent("Y"))->isLit() && dynamic_cast<OutputLed*>(original.findComponent("Y"))->isLit());

    Circuit assigned;
    assigned = original;
    assigned = assigned;
    check("operator= copies and survives self-assignment", assigned.getName() == "Original" && assigned.getWireCount() == 3);

    Pin low(0, Constants::PIN_INPUT);
    Pin high(1, Constants::PIN_INPUT);
    high.setVoltage(5.0);
    check("Pin < and > compare voltages", low < high && high > low && low != high);
}

// Author: Arsheel Abbas (Member A), Hatim Shabbir (Member B), Rushan Ali (Member C)
int main()
{
    testGates();
    testOldFileAndFullAdder();
    testWiringRules();
    testAnalog();
    testFilesAndHistory();
    testCopying();
    check("Every component was deleted (no leaks)", Component::getLiveCount() == 0);

    cout << "Passed: " << passCount << "  Failed: " << failCount << endl;
    return failCount == 0 ? 0 : 1;
}
