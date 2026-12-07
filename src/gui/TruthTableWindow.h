#ifndef TRUTHTABLEWINDOW_H
#define TRUTHTABLEWINDOW_H

#include <TGUI/TGUI.hpp>
#include <functional>
#include <string>

using namespace std;

class TruthTableGenerator;

// Author: Hatim Shabbir (Member B)
class TruthTableWindow
{
    private:
        tgui::ChildWindow::Ptr window;
        tgui::ListView::Ptr table;
        tgui::Label::Ptr note;
        string csv_text;
        int highlighted_row;
        function<void(const string&)> on_export;

    public:
        TruthTableWindow();
        tgui::ChildWindow::Ptr getWidget() const;
        void setOnExport(function<void(const string&)> handler);
        void fill(const TruthTableGenerator& generator, const string& circuitName, bool hasAnalogParts);
        void highlightRow(int row);
        bool isOpen() const;
};

#endif
