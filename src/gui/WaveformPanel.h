#ifndef WAVEFORMPANEL_H
#define WAVEFORMPANEL_H

#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>
#include <SFML/Graphics.hpp>
#include <functional>

class Circuit;

// Author: Rushan Ali (Member C)
class WaveformPanel
{
    private:
        tgui::Panel::Ptr panel;
        tgui::CanvasSFML::Ptr plot;
        tgui::ComboBox::Ptr window_box;
        const sf::Font& font;
        double window_seconds;
        std::function<void()> on_export;
        std::function<void()> on_clear;

    public:
        WaveformPanel(const sf::Font& givenFont);
        tgui::Panel::Ptr getWidget() const;
        double getWindowSeconds() const;
        void setHandlers(std::function<void()> exportHandler, std::function<void()> clearHandler);
        void render(const Circuit& circuit, double currentTime);
};

#endif
