#ifndef PALETTEPANEL_H
#define PALETTEPANEL_H

#include <TGUI/TGUI.hpp>
#include <functional>

class SpriteLibrary;
struct PartInfo;

// Author: Hatim Shabbir (Member B)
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
