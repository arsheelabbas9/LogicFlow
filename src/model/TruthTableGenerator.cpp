#include "TruthTableGenerator.h"
#include "Circuit.h"
#include "Component.h"
#include "InputSwitch.h"
#include "OutputLed.h"
#include <fstream>
#include <sstream>
#include <vector>

using namespace std;

TruthTableGenerator::TruthTableGenerator() : TruthTableGenerator(nullptr)
{
}

TruthTableGenerator::TruthTableGenerator(Circuit* givenCircuit)
    : circuit(givenCircuit), num_inputs(0), num_outputs(0), num_rows(0), last_error("")
{
    for (int r = 0; r < MAX_TRUTH_ROWS; r++)
    {
        for (int c = 0; c < MAX_TRUTH_COLUMNS; c++)
        {
            rows[r][c] = 0;
        }
    }
}

// Changing the circuit forgets the old table
void TruthTableGenerator::setCircuit(Circuit* givenCircuit)
{
    circuit = givenCircuit;
    num_inputs = 0;
    num_outputs = 0;
    num_rows = 0;
}

int TruthTableGenerator::getInputCount() const
{
    return num_inputs;
}

int TruthTableGenerator::getOutputCount() const
{
    return num_outputs;
}

int TruthTableGenerator::getRowCount() const
{
    return num_rows;
}

int TruthTableGenerator::getColumnCount() const
{
    return num_inputs + num_outputs;
}

string TruthTableGenerator::getColumnName(int column) const
{
    if (column < 0 || column >= getColumnCount())
    {
        return "";
    }

    return column_names[column];
}

int TruthTableGenerator::getValue(int row, int column) const
{
    if (row < 0 || row >= num_rows || column < 0 || column >= getColumnCount())
    {
        return 0;
    }

    return rows[row][column];
}

string TruthTableGenerator::getLastError() const
{
    return last_error;
}

// The first switch is the leftmost bit, so the rows count up 000, 001, 010 ...
bool TruthTableGenerator::generate()
{
    num_rows = 0;

    if (circuit == nullptr)
    {
        last_error = "There is no circuit to make a truth table for.";
        return false;
    }

    vector<InputSwitch*> inputs = circuit->getInputs();
    vector<OutputLed*> outputs = circuit->getOutputs();

    if (inputs.empty())
    {
        last_error = "Add at least one switch: switches are the truth table inputs.";
        return false;
    }

    if (outputs.empty())
    {
        last_error = "Add at least one LED: LEDs are the truth table outputs.";
        return false;
    }

    num_inputs = (int)inputs.size();
    num_outputs = (int)outputs.size();

    for (int i = 0; i < num_inputs; i++)
    {
        column_names[i] = inputs[i]->getName();
    }

    for (int o = 0; o < num_outputs; o++)
    {
        column_names[num_inputs + o] = outputs[o]->getName();
    }

    // The sweep moves the switches, so their positions are put back afterwards
    bool savedStates[MAX_TRUTH_INPUTS];

    for (int i = 0; i < num_inputs; i++)
    {
        savedStates[i] = inputs[i]->getState();
    }

    int rowCount = 1 << num_inputs;

    for (int row = 0; row < rowCount; row++)
    {
        for (int i = 0; i < num_inputs; i++)
        {
            int bitValue = (row >> (num_inputs - 1 - i)) & 1;

            inputs[i]->setState(bitValue == 1);
            rows[row][i] = bitValue;
        }

        circuit->settle();

        for (int o = 0; o < num_outputs; o++)
        {
            rows[row][num_inputs + o] = outputs[o]->isLit() ? 1 : 0;
        }
    }

    for (int i = 0; i < num_inputs; i++)
    {
        inputs[i]->setState(savedStates[i]);
    }

    num_rows = rowCount;
    last_error = "";
    return true;
}

string TruthTableGenerator::toCSV() const
{
    ostringstream csv;

    for (int c = 0; c < getColumnCount(); c++)
    {
        csv << (c > 0 ? "," : "") << column_names[c];
    }

    csv << "\n";

    for (int r = 0; r < num_rows; r++)
    {
        for (int c = 0; c < getColumnCount(); c++)
        {
            csv << (c > 0 ? "," : "") << rows[r][c];
        }

        csv << "\n";
    }

    return csv.str();
}

bool TruthTableGenerator::exportCSV(const string& fileName) const
{
    if (num_rows < 1)
    {
        return false;
    }

    ofstream outFile(fileName.c_str());

    if (!outFile.is_open())
    {
        return false;
    }

    outFile << toCSV();
    return true;
}

// Text version, inputs and outputs split by ||
ostream& operator<<(ostream& out, const TruthTableGenerator& generator)
{
    for (int c = 0; c < generator.getColumnCount(); c++)
    {
        out << (c == generator.num_inputs ? " || " : (c > 0 ? " | " : "")) << generator.column_names[c];
    }

    out << endl;

    for (int r = 0; r < generator.num_rows; r++)
    {
        for (int c = 0; c < generator.getColumnCount(); c++)
        {
            out << (c == generator.num_inputs ? " || " : (c > 0 ? " | " : "")) << generator.rows[r][c];
        }

        out << endl;
    }

    return out;
}
