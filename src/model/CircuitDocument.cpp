#include "CircuitDocument.h"
#include "CircuitFile.h"
#include "Component.h"

using namespace std;

CircuitDocument::CircuitDocument() : CircuitDocument("Untitled")
{
}

CircuitDocument::CircuitDocument(const string& givenName) : circuit(givenName), file_path(""), dirty(false), last_error("")
{
}

Circuit& CircuitDocument::getCircuit()
{
    return circuit;
}

const Circuit& CircuitDocument::getCircuit() const
{
    return circuit;
}

string CircuitDocument::getFilePath() const
{
    return file_path;
}

bool CircuitDocument::hasFilePath() const
{
    return !file_path.empty();
}

bool CircuitDocument::isDirty() const
{
    return dirty;
}

// Used for changes that are saved but not undoable, such as flipping a switch
void CircuitDocument::markDirty()
{
    dirty = true;
}

string CircuitDocument::getLastError() const
{
    return last_error;
}

// The window title: circuit name, a star when there are unsaved changes
string CircuitDocument::getTitle() const
{
    return circuit.getName() + (dirty ? " *" : "");
}

void CircuitDocument::newCircuit(const string& givenName)
{
    circuit.clear();
    Component::resetIdCounter();
    circuit.setName(givenName);
    history.clear();
    file_path = "";
    dirty = false;
}

// A bad file leaves the open circuit as it was
bool CircuitDocument::open(const string& givenPath)
{
    CircuitFile reader(givenPath);

    if (!reader.load(circuit))
    {
        last_error = reader.getLastError();
        return false;
    }

    history.clear();
    file_path = givenPath;
    dirty = false;
    return true;
}

bool CircuitDocument::save()
{
    if (file_path.empty())
    {
        last_error = "Choose a file name first.";
        return false;
    }

    return saveAs(file_path);
}

bool CircuitDocument::saveAs(const string& givenPath)
{
    CircuitFile writer(givenPath);

    if (!writer.save(circuit))
    {
        last_error = writer.getLastError();
        return false;
    }

    file_path = givenPath;
    dirty = false;
    return true;
}

// Called after a change succeeded, with the circuit as it was just before the change
void CircuitDocument::commit(const string& snapshotBefore)
{
    history.record(snapshotBefore);
    dirty = true;
}

bool CircuitDocument::canUndo() const
{
    return history.canUndo();
}

bool CircuitDocument::canRedo() const
{
    return history.canRedo();
}

bool CircuitDocument::undo()
{
    if (!history.undo(circuit))
    {
        return false;
    }

    dirty = true;
    return true;
}

bool CircuitDocument::redo()
{
    if (!history.redo(circuit))
    {
        return false;
    }

    dirty = true;
    return true;
}
