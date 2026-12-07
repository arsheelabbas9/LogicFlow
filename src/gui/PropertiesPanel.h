#ifndef PROPERTIESPANEL_H
#define PROPERTIESPANEL_H

#include <TGUI/TGUI.hpp>
#include <functional>
#include <string>
#include <vector>

using namespace std;

class Circuit;
class Component;
class Wire;
class Probe;

// Author: Rushan Ali (Member C)
class PropertiesPanel
{
    public:
        using RenameHandler = function<bool(Component*, const string&)>;
        using ValueHandler = function<bool(Component*, int, double)>;
        using ActionHandler = function<void()>;

    private:
        tgui::Panel::Ptr panel;
        tgui::Label::Ptr readings;
        Component* shown_part;
        Wire* shown_wire;
        Probe* shown_probe;
        string last_readings;
        RenameHandler on_rename;
        ValueHandler on_value;
        ActionHandler on_delete;
        ActionHandler on_add_probe;
        ActionHandler on_truth_table;

        float addTitle(const string& title, const string& subtitle);
        tgui::Button::Ptr addButton(const string& text, float y, ActionHandler handler);
        string readingsFor(const Circuit& circuit) const;

    public:
        PropertiesPanel();
        tgui::Panel::Ptr getWidget() const;
        void setHandlers(RenameHandler renameHandler, ValueHandler valueHandler, ActionHandler deleteHandler, ActionHandler probeHandler, ActionHandler tableHandler);
        void showPart(Component* part);
        void showWire(Wire* wire);
        void showProbe(Probe* probe);
        void showCircuit(const Circuit& circuit);
        void refresh(const Circuit& circuit);
};

#endif
