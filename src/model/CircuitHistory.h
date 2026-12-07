#ifndef CIRCUITHISTORY_H
#define CIRCUITHISTORY_H

#include <string>
#include <vector>

using namespace std;

class Circuit;

// Author: Arsheel Abbas (Member A)
class CircuitHistory
{
    private:
        vector<string> undo_stack;
        vector<string> redo_stack;
        int limit;

    public:
        CircuitHistory();
        CircuitHistory(int givenLimit);
        void record(const Circuit& circuit);
        void record(const string& snapshotText);
        bool canUndo() const;
        bool canRedo() const;
        bool undo(Circuit& circuit);
        bool redo(Circuit& circuit);
        int getUndoCount() const;
        void clear();
};

#endif
