#ifndef CIRCUITFILE_H
#define CIRCUITFILE_H

#include <string>
#include <iostream>

using namespace std;

class Circuit;

// Author: Arsheel Abbas (Member A)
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
