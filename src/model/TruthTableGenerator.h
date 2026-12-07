#ifndef TRUTHTABLEGENERATOR_H
#define TRUTHTABLEGENERATOR_H

#include "Constants.h"
#include <string>
#include <iostream>

using namespace std;

class Circuit;

// Author: Hatim Shabbir (Member B)
class TruthTableGenerator
{
    private:
        Circuit* circuit;
        int rows[Constants::MAX_TRUTH_ROWS][Constants::MAX_TRUTH_COLUMNS];
        string column_names[Constants::MAX_TRUTH_COLUMNS];
        int num_inputs;
        int num_outputs;
        int num_rows;
        string last_error;

    public:
        TruthTableGenerator();
        TruthTableGenerator(Circuit* givenCircuit);
        void setCircuit(Circuit* givenCircuit);
        int getInputCount() const;
        int getOutputCount() const;
        int getRowCount() const;
        int getColumnCount() const;
        string getColumnName(int column) const;
        int getValue(int row, int column) const;
        string getLastError() const;
        bool generate();
        string toCSV() const;
        bool exportCSV(const string& fileName) const;
        friend ostream& operator<<(ostream& out, const TruthTableGenerator& generator);
};

#endif
