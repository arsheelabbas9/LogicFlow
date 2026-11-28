#ifndef CIRCUITDOCUMENT_H
#define CIRCUITDOCUMENT_H

#include "Circuit.h"
#include "CircuitHistory.h"
#include <string>

using namespace std;

// The circuit being edited plus everything about it as a document:
// which file it came from, whether it has unsaved changes, and its undo history
// Composition: the document owns the circuit and the history
// Kept apart from the window so it can be tested without a GUI (single responsibility)
class CircuitDocument
{
    private:
        Circuit circuit;
        CircuitHistory history;
        string file_path;
        bool dirty;
        string last_error;

    public:
        CircuitDocument();
        CircuitDocument(const string& givenName);
        Circuit& getCircuit();
        const Circuit& getCircuit() const;
        string getFilePath() const;
        bool hasFilePath() const;
        bool isDirty() const;
        void markDirty();
        string getLastError() const;
        string getTitle() const;

        void newCircuit(const string& givenName);
        bool open(const string& givenPath);
        bool save();
        bool saveAs(const string& givenPath);

        void commit(const string& snapshotBefore);
        bool canUndo() const;
        bool canRedo() const;
        bool undo();
        bool redo();
};

#endif
