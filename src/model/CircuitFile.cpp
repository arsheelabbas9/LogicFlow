#include "CircuitFile.h"
#include "Circuit.h"
#include "Component.h"
#include "Wire.h"
#include "Probe.h"
#include "ComponentFactory.h"
#include "Constants.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>

using namespace std;

CircuitFile::CircuitFile() : CircuitFile("circuit.lfc")
{
}

CircuitFile::CircuitFile(const string& givenFileName) : file_name(givenFileName), last_error("")
{
}

string CircuitFile::getFileName() const
{
    return file_name;
}

void CircuitFile::setFileName(const string& givenFileName)
{
    file_name = givenFileName;
}

string CircuitFile::getLastError() const
{
    return last_error;
}

bool CircuitFile::exists() const
{
    ifstream testFile(file_name.c_str());

    return testFile.is_open();
}

// Parts first, then wires, then probes, so loading can rebuild them in that order
void CircuitFile::write(const Circuit& circuit, ostream& out)
{
    out << setprecision(10);
    out << FILE_HEADER << " " << FILE_VERSION << endl;
    out << "NAME " << circuit.getName() << endl;

    for (int i = 0; i < circuit.getComponentCount(); i++)
    {
        const Component* part = circuit.getComponentAt(i);

        out << "PART " << part->typeName() << " " << part->getName() << " " << part->getX() << " " << part->getY();

        for (int p = 0; p < part->getParameterCount(); p++)
        {
            out << " " << part->getParameter(p);
        }

        out << endl;
    }

    for (int i = 0; i < circuit.getWireCount(); i++)
    {
        const Wire* wire = circuit.getWireAt(i);

        out << "WIRE " << wire->getFromComponent()->getName() << " " << wire->getToComponent()->getName() << " " << wire->getToPin() << endl;
    }

    for (int i = 0; i < circuit.getProbeCount(); i++)
    {
        const Wire* wire = circuit.getProbeAt(i)->getWire();

        out << "PROBE " << wire->getFromComponent()->getName() << " " << wire->getToComponent()->getName() << " " << wire->getToPin() << endl;
    }

    out << "END" << endl;
}

string CircuitFile::toText(const Circuit& circuit)
{
    ostringstream text;

    write(circuit, text);
    return text.str();
}

bool CircuitFile::save(const Circuit& circuit)
{
    ofstream outFile(file_name.c_str());

    if (!outFile.is_open())
    {
        last_error = "Could not open " + file_name + " for writing.";
        return false;
    }

    write(circuit, outFile);
    last_error = "";
    return true;
}

// Reads line by line into an empty circuit, the first bad line stops it with its line number
bool CircuitFile::readInto(istream& in, Circuit& circuit)
{
    string lineText = "";
    int lineNumber = 0;
    int version = 0;
    bool needsLayout = false;

    while (getline(in, lineText))
    {
        lineNumber++;
        istringstream lineStream(lineText);
        string keyword = "";

        lineStream >> keyword;

        // Blank lines and lines starting with # are skipped
        if (keyword.empty() || keyword[0] == '#')
        {
            continue;
        }

        if (version == 0)
        {
            if (keyword != FILE_HEADER)
            {
                last_error = "This is not a LogicFlow circuit file.";
                return false;
            }

            version = 1;
            lineStream >> version;
            continue;
        }

        string problem = "";

        if (keyword == "NAME")
        {
            string circuitName = "";

            if (lineStream >> circuitName)
            {
                circuit.setName(circuitName);
            }
            else
            {
                problem = "the circuit name is missing";
            }
        }
        else if (keyword == "PART")
        {
            string typeWord = "";
            string partName = "";

            if (!(lineStream >> typeWord >> partName))
            {
                problem = "a part needs a type and a name";
            }
            else
            {
                Component* newPart = ComponentFactory::create(typeWord, partName);
                double posX = 0.0;
                double posY = 0.0;

                if (newPart == nullptr)
                {
                    problem = "unknown part type " + typeWord;
                }
                else
                {
                    if (lineStream >> posX >> posY)
                    {
                        newPart->setPosition(posX, posY);
                    }
                    else
                    {
                        needsLayout = true;
                    }

                    double value = 0.0;

                    for (int p = 0; p < newPart->getParameterCount() && problem.empty() && (lineStream >> value); p++)
                    {
                        if (!newPart->setParameter(p, value))
                        {
                            problem = "bad value for " + newPart->getParameterName(p);
                        }
                    }

                    if (problem.empty() && !circuit.addComponent(newPart))
                    {
                        problem = circuit.getLastError();
                    }

                    if (!problem.empty())
                    {
                        delete newPart;
                    }
                }
            }
        }
        else if (keyword == "WIRE" || keyword == "PROBE")
        {
            string fromName = "";
            string toName = "";
            int toPin = 0;

            if (!(lineStream >> fromName >> toName >> toPin))
            {
                problem = "a wire needs a start part, an end part and an input number";
            }
            else if (circuit.findComponent(fromName) == nullptr || circuit.findComponent(toName) == nullptr)
            {
                problem = "it refers to a part that does not exist";
            }
            else if (keyword == "WIRE")
            {
                if (circuit.connect(circuit.findComponent(fromName), circuit.findComponent(toName), toPin) == nullptr)
                {
                    problem = circuit.getLastError();
                }
            }
            else
            {
                Wire* probedWire = circuit.findWireInto(circuit.findComponent(toName), toPin);

                if (probedWire == nullptr || probedWire->getFromComponent() != circuit.findComponent(fromName))
                {
                    problem = "the probe is on a wire that does not exist";
                }
                else if (circuit.addProbe(probedWire) == nullptr)
                {
                    problem = circuit.getLastError();
                }
            }
        }
        else if (keyword == "OUTPUT")
        {
            // Interim demo files marked a gate as an output, now an LED shows it
            string outputName = "";
            Component* outputPart = nullptr;

            if (lineStream >> outputName)
            {
                outputPart = circuit.findComponent(outputName);
            }

            if (outputPart == nullptr)
            {
                problem = "the output part does not exist";
            }
            else
            {
                Component* led = ComponentFactory::create("LED", circuit.suggestName(outputName.substr(0, MAX_NAME_LENGTH - 2) + "L"));

                if (!circuit.addComponent(led))
                {
                    problem = circuit.getLastError();
                    delete led;
                }
                else if (circuit.connect(outputPart, led, 0) == nullptr)
                {
                    problem = circuit.getLastError();
                }

                needsLayout = true;
            }
        }
        else if (keyword == "END")
        {
            break;
        }
        else
        {
            problem = "unknown keyword " + keyword;
        }

        if (!problem.empty())
        {
            last_error = "Line " + to_string(lineNumber) + ": " + problem + ".";
            return false;
        }
    }

    if (version == 0)
    {
        last_error = "The file is empty or not a LogicFlow circuit file.";
        return false;
    }

    if (needsLayout)
    {
        autoLayout(circuit);
    }

    last_error = "";
    return true;
}

// Places parts in columns by how many wires a signal crosses to reach them
void CircuitFile::autoLayout(Circuit& circuit)
{
    int count = circuit.getComponentCount();
    vector<int> level(count, 0);

    // Enough passes for the longest chain, there are no loops
    for (int pass = 0; pass < count; pass++)
    {
        for (int w = 0; w < circuit.getWireCount(); w++)
        {
            const Wire* wire = circuit.getWireAt(w);
            int fromSpot = -1;
            int toSpot = -1;

            for (int i = 0; i < count; i++)
            {
                if (circuit.getComponentAt(i) == wire->getFromComponent())
                {
                    fromSpot = i;
                }

                if (circuit.getComponentAt(i) == wire->getToComponent())
                {
                    toSpot = i;
                }
            }

            if (fromSpot >= 0 && toSpot >= 0 && level[toSpot] < level[fromSpot] + 1)
            {
                level[toSpot] = level[fromSpot] + 1;
            }
        }
    }

    vector<int> filled(count + 1, 0);

    for (int i = 0; i < count; i++)
    {
        circuit.getComponentAt(i)->setPosition(80.0 + level[i] * 220.0, 80.0 + filled[level[i]] * 140.0);
        filled[level[i]]++;
    }
}

// Checks the whole file on a scratch circuit first, so a bad file never wipes the current circuit
bool CircuitFile::load(Circuit& circuit)
{
    ifstream inFile(file_name.c_str());

    if (!inFile.is_open())
    {
        last_error = "Could not open " + file_name + ".";
        return false;
    }

    ostringstream wholeFile;

    wholeFile << inFile.rdbuf();
    return fromText(wholeFile.str(), circuit);
}

bool CircuitFile::fromText(const string& text, Circuit& circuit)
{
    {
        Circuit scratchCircuit;
        istringstream firstPass(text);

        if (!readInto(firstPass, scratchCircuit))
        {
            return false;
        }
    }

    circuit.clear();
    circuit.setName("Untitled");
    istringstream secondPass(text);

    return readInto(secondPass, circuit);
}
