#include "CircuitHistory.h"
#include "Circuit.h"
#include "CircuitFile.h"
#include "Constants.h"

using namespace std;

CircuitHistory::CircuitHistory() : CircuitHistory(HISTORY_LIMIT)
{
}

CircuitHistory::CircuitHistory(int givenLimit) : limit(givenLimit > 0 ? givenLimit : HISTORY_LIMIT)
{
}

// A new change makes the old redo steps meaningless, so they are dropped
void CircuitHistory::record(const Circuit& circuit)
{
    record(CircuitFile::toText(circuit));
}

// For changes that might be refused: the window takes the snapshot first and records it only on success
void CircuitHistory::record(const string& snapshotText)
{
    undo_stack.push_back(snapshotText);
    redo_stack.clear();

    if ((int)undo_stack.size() > limit)
    {
        undo_stack.erase(undo_stack.begin());
    }
}

bool CircuitHistory::canUndo() const
{
    return !undo_stack.empty();
}

bool CircuitHistory::canRedo() const
{
    return !redo_stack.empty();
}

// The present state goes onto the redo stack, the newest snapshot comes back
bool CircuitHistory::undo(Circuit& circuit)
{
    if (undo_stack.empty())
    {
        return false;
    }

    string present = CircuitFile::toText(circuit);
    CircuitFile reader;

    if (!reader.fromText(undo_stack.back(), circuit))
    {
        return false;
    }

    undo_stack.pop_back();
    redo_stack.push_back(present);
    return true;
}

bool CircuitHistory::redo(Circuit& circuit)
{
    if (redo_stack.empty())
    {
        return false;
    }

    string present = CircuitFile::toText(circuit);
    CircuitFile reader;

    if (!reader.fromText(redo_stack.back(), circuit))
    {
        return false;
    }

    redo_stack.pop_back();
    undo_stack.push_back(present);
    return true;
}

int CircuitHistory::getUndoCount() const
{
    return (int)undo_stack.size();
}

void CircuitHistory::clear()
{
    undo_stack.clear();
    redo_stack.clear();
}
