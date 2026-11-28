#ifndef CIRCUITHISTORY_H
#define CIRCUITHISTORY_H

#include <string>
#include <vector>

using namespace std;

class Circuit;

// Undo and redo with the Memento idea: before every change the window records a snapshot
// (the circuit saved as text); undo puts the newest snapshot back
// The circuit itself never knows it is being recorded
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
