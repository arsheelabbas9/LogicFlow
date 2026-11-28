#ifndef PALETTEPANEL_H
#define PALETTEPANEL_H

#include <TGUI/TGUI.hpp>
#include <functional>

class SpriteLibrary;
struct PartInfo;

// The list of parts on the left, grouped (Inputs, Gates, Analog, Outputs)
// Pressing a part tells the window, which starts placing it on the canvas
class PalettePanel
{
    private:
        tgui::ScrollablePanel::Ptr panel;
        std::function<void(const PartInfo&)> on_pick;

    public:
        PalettePanel(const SpriteLibrary& library);
        tgui::ScrollablePanel::Ptr getWidget() const;
        void setOnPick(std::function<void(const PartInfo&)> handler);
};

#endif
