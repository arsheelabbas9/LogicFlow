#ifndef CIRCUITFILE_H
#define CIRCUITFILE_H

#include <string>
#include <iostream>

using namespace std;

class Circuit;

// Saves a circuit as text and loads it back (single responsibility: Circuit knows nothing about files)
//
// Format version 2, one item per line, parts referred to by name:
//   LOGICFLOW 2
//   NAME HalfAdder
//   PART SWITCH A 80 120 0        type, name, x, y, then the part's parameters in order
//   PART XOR Sum 300 100
//   WIRE A Sum 0                  output of A into input 0 of Sum
//   PROBE A Sum 0                 a probe on that wire
//   END
// Version 1 files from the interim demo (no positions, OUTPUT lines) still load: parts are
// laid out automatically and every OUTPUT gate gets an LED wired to it.
class CircuitFile
{
    private:
        string file_name;
        string last_error;
        bool readInto(istream& in, Circuit& circuit);
        static void autoLayout(Circuit& circuit);

    public:
        CircuitFile();
        CircuitFile(const string& givenFileName);
        string getFileName() const;
        void setFileName(const string& givenFileName);
        string getLastError() const;
        bool exists() const;
        bool save(const Circuit& circuit);
        bool load(Circuit& circuit);
        static void write(const Circuit& circuit, ostream& out);
        static string toText(const Circuit& circuit);
        bool fromText(const string& text, Circuit& circuit);
};

#endif
