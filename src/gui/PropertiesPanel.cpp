#include "PropertiesPanel.h"
#include "ValueText.h"
#include "Circuit.h"
#include "Component.h"
#include "Wire.h"
#include "Probe.h"
#include "Constants.h"
#include <sstream>

using namespace std;

static const float PANEL_PADDING = 14.0f;

PropertiesPanel::PropertiesPanel()
    : panel(tgui::Panel::create()), readings(nullptr), shown_part(nullptr), shown_wire(nullptr), shown_probe(nullptr), last_readings("")
{
    panel->getRenderer()->setBackgroundColor(tgui::Color(30, 33, 41));
}

tgui::Panel::Ptr PropertiesPanel::getWidget() const
{
    return panel;
}

void PropertiesPanel::setHandlers(RenameHandler renameHandler, ValueHandler valueHandler, ActionHandler deleteHandler, ActionHandler probeHandler, ActionHandler tableHandler)
{
    on_rename = renameHandler;
    on_value = valueHandler;
    on_delete = deleteHandler;
    on_add_probe = probeHandler;
    on_truth_table = tableHandler;
}

// Clears the panel and puts a big title and a grey subtitle at the top, gives back the next free y
float PropertiesPanel::addTitle(const string& title, const string& subtitle)
{
    panel->removeAllWidgets();
    readings = nullptr;
    last_readings = "";

    tgui::Label::Ptr titleLabel = tgui::Label::create(title);

    titleLabel->setPosition({PANEL_PADDING, 12.0f});
    titleLabel->setTextSize(18);
    titleLabel->getRenderer()->setTextColor(tgui::Color(255, 204, 64));
    panel->add(titleLabel);

    tgui::Label::Ptr subtitleLabel = tgui::Label::create(subtitle);

    subtitleLabel->setPosition({PANEL_PADDING, 40.0f});
    subtitleLabel->setTextSize(13);
    subtitleLabel->getRenderer()->setTextColor(tgui::Color(150, 160, 175));
    panel->add(subtitleLabel);
    return 72.0f;
}

tgui::Button::Ptr PropertiesPanel::addButton(const string& text, float y, ActionHandler handler)
{
    tgui::Button::Ptr button = tgui::Button::create(text);

    button->setPosition({PANEL_PADDING, y});
    button->setSize({"100% - 28", 30});
    button->onPress([handler]() {
        if (handler)
        {
            handler();
        }
    });
    panel->add(button);
    return button;
}

// A part: editable name, one edit box per parameter, live pin voltages and a delete button
void PropertiesPanel::showPart(Component* part)
{
    shown_part = part;
    shown_wire = nullptr;
    shown_probe = nullptr;
    float y = addTitle(part->getName(), part->describe());

    tgui::Label::Ptr nameLabel = tgui::Label::create("Name");
    nameLabel->setPosition({PANEL_PADDING, y});
    nameLabel->setTextSize(13);
    panel->add(nameLabel);

    tgui::EditBox::Ptr nameBox = tgui::EditBox::create();
    nameBox->setPosition({PANEL_PADDING, y + 20.0f});
    nameBox->setSize({"100% - 28", 28});
    nameBox->setText(part->getName());
    nameBox->setMaximumCharacters(MAX_NAME_LENGTH);
    nameBox->onReturnOrUnfocus([this, part, nameBox](const tgui::String& text) {
        string newName = text.toStdString();

        if (newName != part->getName() && on_rename && !on_rename(part, newName))
        {
            nameBox->setText(part->getName());
        }
    });
    panel->add(nameBox);
    y += 60.0f;

    for (int p = 0; p < part->getParameterCount(); p++)
    {
        tgui::Label::Ptr valueLabel = tgui::Label::create(part->getParameterName(p));
        valueLabel->setPosition({PANEL_PADDING, y});
        valueLabel->setTextSize(13);
        panel->add(valueLabel);

        tgui::EditBox::Ptr valueBox = tgui::EditBox::create();
        valueBox->setPosition({PANEL_PADDING, y + 20.0f});
        valueBox->setSize({"100% - 28", 28});
        valueBox->setText(formatValue(part->getParameter(p), ""));
        valueBox->onReturnOrUnfocus([this, part, p, valueBox](const tgui::String& text) {
            double value = 0.0;

            if (!parseValue(text.toStdString(), value))
            {
                valueBox->setText(formatValue(part->getParameter(p), ""));
                return;
            }

            if (value != part->getParameter(p) && on_value && !on_value(part, p, value))
            {
                valueBox->setText(formatValue(part->getParameter(p), ""));
                return;
            }

            valueBox->setText(formatValue(part->getParameter(p), ""));
        });
        panel->add(valueBox);
        y += 60.0f;
    }

    if (part->getParameterCount() > 0)
    {
        tgui::Label::Ptr hint = tgui::Label::create("Type values like 4.7k, 10u or 2m, then Enter.");
        hint->setPosition({PANEL_PADDING, y - 4.0f});
        hint->setTextSize(11);
        hint->getRenderer()->setTextColor(tgui::Color(120, 130, 145));
        panel->add(hint);
        y += 22.0f;
    }

    readings = tgui::Label::create("");
    readings->setPosition({PANEL_PADDING, y + 4.0f});
    readings->setTextSize(13);
    readings->getRenderer()->setTextColor(tgui::Color(120, 200, 255));
    panel->add(readings);

    addButton("Delete part (Del)", y + 150.0f, on_delete);
}

void PropertiesPanel::showWire(Wire* wire)
{
    shown_part = nullptr;
    shown_wire = wire;
    shown_probe = nullptr;
    float y = addTitle("Wire", wire->getFromComponent()->getName() + "  ->  " + wire->getToComponent()->getName() + " input " + to_string(wire->getToPin()));

    readings = tgui::Label::create("");
    readings->setPosition({PANEL_PADDING, y});
    readings->setTextSize(13);
    readings->getRenderer()->setTextColor(tgui::Color(120, 200, 255));
    panel->add(readings);

    addButton("Add probe (P)", y + 70.0f, on_add_probe);
    addButton("Delete wire (Del)", y + 110.0f, on_delete);

    tgui::Label::Ptr hint = tgui::Label::create("Tip: drag a wire's input end to\nmove it to another pin.");
    hint->setPosition({PANEL_PADDING, y + 156.0f});
    hint->setTextSize(12);
    hint->getRenderer()->setTextColor(tgui::Color(120, 130, 145));
    panel->add(hint);
}

void PropertiesPanel::showProbe(Probe* probe)
{
    shown_part = nullptr;
    shown_wire = nullptr;
    shown_probe = probe;
    const Wire* wire = probe->getWire();
    float y = addTitle("Probe " + probe->getName(), "on " + wire->getFromComponent()->getName() + " -> " + wire->getToComponent()->getName());

    readings = tgui::Label::create("");
    readings->setPosition({PANEL_PADDING, y});
    readings->setTextSize(13);
    readings->getRenderer()->setTextColor(tgui::Color(120, 200, 255));
    panel->add(readings);

    addButton("Remove probe (Del)", y + 110.0f, on_delete);
}

// Nothing selected: what the circuit contains and how to start
void PropertiesPanel::showCircuit(const Circuit& circuit)
{
    shown_part = nullptr;
    shown_wire = nullptr;
    shown_probe = nullptr;
    float y = addTitle(circuit.getName(), "Nothing selected");

    readings = tgui::Label::create("");
    readings->setPosition({PANEL_PADDING, y});
    readings->setTextSize(13);
    readings->getRenderer()->setTextColor(tgui::Color(200, 206, 215));
    panel->add(readings);

    addButton("Truth table (Ctrl+T)", y + 96.0f, on_truth_table);

    tgui::Label::Ptr help = tgui::Label::create(
        "How to build:\n"
        " - drag parts from the left\n"
        " - drag from a pin to a pin to wire\n"
        " - click a switch to flip it\n"
        " - click a wire, then P, to probe it\n"
        " - Del deletes, Ctrl+Z undoes\n"
        " - right-drag or wheel to move\n"
        "   and zoom the view");
    help->setPosition({PANEL_PADDING, y + 146.0f});
    help->setTextSize(12);
    help->getRenderer()->setTextColor(tgui::Color(130, 140, 155));
    panel->add(help);
}

// Live text for the selection, worked out fresh every frame
string PropertiesPanel::readingsFor(const Circuit& circuit) const
{
    ostringstream text;

    if (shown_part != nullptr)
    {
        text << "Live values\n";

        for (int i = 0; i < shown_part->countInputPins(); i++)
        {
            text << " in" << i << ":  " << formatValue(shown_part->getInputVoltage(i), "V") << (shown_part->getInputVoltage(i) > THRESHOLD_VOLTAGE ? "  (1)" : "  (0)");
            text << (circuit.findWireInto(shown_part, i) == nullptr ? "  free" : "") << "\n";
        }

        if (shown_part->hasOutput())
        {
            text << " out:  " << formatValue(shown_part->getOutputVoltage(), "V") << (shown_part->isOutputHigh() ? "  (1)" : "  (0)") << "\n";
        }
        else
        {
            text << " showing:  " << (shown_part->isOutputHigh() ? "ON" : "off") << "\n";
        }
    }
    else if (shown_wire != nullptr)
    {
        double voltage = shown_wire->getVoltage();

        text << "Carrying " << formatValue(voltage, "V") << (voltage > THRESHOLD_VOLTAGE ? "  (logic 1)" : "  (logic 0)");
    }
    else if (shown_probe != nullptr)
    {
        text << "Now:  " << formatValue(shown_probe->getLatestVoltage(), "V") << "\n";
        text << "Max:  " << formatValue(shown_probe->getMaximum(), "V") << "\n";
        text << "Min:  " << formatValue(shown_probe->getMinimum(), "V") << "\n";
        text << "Avg:  " << formatValue(shown_probe->getAverage(), "V") << "\n";
        text << "Samples:  " << shown_probe->getSampleCount();
    }
    else
    {
        text << circuit.getComponentCount() << " parts, " << circuit.getWireCount() << " wires, " << circuit.getProbeCount() << " probes\n";
        text << circuit.getInputs().size() << " switches (truth table inputs)\n";
        text << circuit.getOutputs().size() << " LEDs (truth table outputs)";
    }

    return text.str();
}

// Only touches the label when the text changed, so the panel does not flicker
void PropertiesPanel::refresh(const Circuit& circuit)
{
    if (readings == nullptr)
    {
        return;
    }

    string text = readingsFor(circuit);

    if (text != last_readings)
    {
        readings->setText(text);
        last_readings = text;
    }
}
