#include "TruthTableWindow.h"
#include "TruthTableGenerator.h"
#include <algorithm>

using namespace std;

TruthTableWindow::TruthTableWindow()
    : window(tgui::ChildWindow::create("Truth table")), table(tgui::ListView::create()), note(tgui::Label::create("")), csv_text(""), highlighted_row(-1)
{
    window->setCloseBehavior(tgui::ChildWindow::CloseBehavior::Hide);
    window->setResizable(true);
    window->setVisible(false);

    table->setPosition({8, 8});
    table->setSize({"100% - 16", "100% - 96"});
    table->setShowVerticalGridLines(true);
    window->add(table);

    note->setPosition({10, "100% - 84"});
    note->setTextSize(12);
    note->getRenderer()->setTextColor(tgui::Color(150, 160, 175));
    window->add(note);

    tgui::Button::Ptr exportButton = tgui::Button::create("Export CSV");
    exportButton->setPosition({"100% - 120", "100% - 36"});
    exportButton->setSize({110, 28});
    exportButton->onPress([this]() {
        if (on_export)
        {
            on_export(csv_text);
        }
    });
    window->add(exportButton);
}

tgui::ChildWindow::Ptr TruthTableWindow::getWidget() const
{
    return window;
}

void TruthTableWindow::setOnExport(function<void(const string&)> handler)
{
    on_export = handler;
}

// Inputs first, a gap, then outputs marked with an arrow
void TruthTableWindow::fill(const TruthTableGenerator& generator, const string& circuitName, bool hasAnalogParts)
{
    table->removeAllItems();
    table->removeAllColumns();
    highlighted_row = -1;
    csv_text = generator.toCSV();

    for (int c = 0; c < generator.getColumnCount(); c++)
    {
        bool isOutput = c >= generator.getInputCount();
        string header = isOutput ? "-> " + generator.getColumnName(c) : generator.getColumnName(c);

        table->addColumn(header, max(60.0f, 14.0f + 9.0f * header.length()), tgui::HorizontalAlignment::Center);
    }

    for (int r = 0; r < generator.getRowCount(); r++)
    {
        vector<tgui::String> cells;

        for (int c = 0; c < generator.getColumnCount(); c++)
        {
            cells.push_back(to_string(generator.getValue(r, c)));
        }

        table->addItem(cells);
    }

    float width = 30.0f;

    for (int c = 0; c < generator.getColumnCount(); c++)
    {
        width += table->getColumnWidth(c);
    }

    window->setTitle("Truth table - " + circuitName);
    window->setClientSize({max(360.0f, width), min(640.0f, 136.0f + 22.0f * generator.getRowCount())});
    note->setText(hasAnalogParts ? "Analog parts are shown at their settled values.\nThe highlighted row matches the switches now."
                                 : "The highlighted row matches the switches now.\nFlip a switch on the canvas to see it move.");
    window->setVisible(true);
    window->moveToFront();
}

void TruthTableWindow::highlightRow(int row)
{
    if (row != highlighted_row && row >= 0 && row < (int)table->getItemCount())
    {
        table->setSelectedItem(row);
        highlighted_row = row;
    }
}

bool TruthTableWindow::isOpen() const
{
    return window->isVisible();
}
