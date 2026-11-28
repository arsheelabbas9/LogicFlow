#include "WaveformPanel.h"
#include "UiStyle.h"
#include "DrawHelpers.h"
#include "ValueText.h"
#include "Circuit.h"
#include "Probe.h"
#include "Wire.h"
#include "Component.h"
#include <cmath>
#include <algorithm>

using namespace std;

static const double WINDOW_CHOICES[] = {0.01, 0.1, 1.0, 2.0, 5.0, 10.0};
static const char* WINDOW_NAMES[] = {"10 ms", "100 ms", "1 s", "2 s", "5 s", "10 s"};

WaveformPanel::WaveformPanel(const sf::Font& givenFont)
    : panel(tgui::Panel::create()), plot(tgui::CanvasSFML::create()), window_box(tgui::ComboBox::create()), font(givenFont), window_seconds(5.0)
{
    panel->getRenderer()->setBackgroundColor(tgui::Color(30, 33, 41));

    tgui::Label::Ptr title = tgui::Label::create("Waveforms");
    title->setPosition({10, 6});
    title->setTextSize(14);
    title->getRenderer()->setTextColor(tgui::Color(225, 230, 238));
    panel->add(title);

    tgui::Label::Ptr windowLabel = tgui::Label::create("Window");
    windowLabel->setPosition({110, 8});
    windowLabel->setTextSize(12);
    windowLabel->getRenderer()->setTextColor(tgui::Color(150, 160, 175));
    panel->add(windowLabel);

    for (int i = 0; i < 6; i++)
    {
        window_box->addItem(WINDOW_NAMES[i]);
    }

    window_box->setSelectedItemByIndex(4);
    window_box->setPosition({162, 4});
    window_box->setSize({90, 24});
    window_box->onItemSelect([this]() {
        int index = window_box->getSelectedItemIndex();

        if (index >= 0 && index < 6)
        {
            window_seconds = WINDOW_CHOICES[index];
        }
    });
    panel->add(window_box);

    tgui::Button::Ptr exportButton = tgui::Button::create("Export CSV");
    exportButton->setPosition({"100% - 210", 4});
    exportButton->setSize({100, 24});
    exportButton->onPress([this]() {
        if (on_export)
        {
            on_export();
        }
    });
    panel->add(exportButton);

    tgui::Button::Ptr clearButton = tgui::Button::create("Clear");
    clearButton->setPosition({"100% - 104", 4});
    clearButton->setSize({94, 24});
    clearButton->onPress([this]() {
        if (on_clear)
        {
            on_clear();
        }
    });
    panel->add(clearButton);

    plot->setPosition({0, 32});
    plot->setSize({"100%", "100% - 32"});
    panel->add(plot);
}

tgui::Panel::Ptr WaveformPanel::getWidget() const
{
    return panel;
}

double WaveformPanel::getWindowSeconds() const
{
    return window_seconds;
}

void WaveformPanel::setHandlers(std::function<void()> exportHandler, std::function<void()> clearHandler)
{
    on_export = exportHandler;
    on_clear = clearHandler;
}

// Time runs left to right and ends at "now"; the voltage axis always shows 0 V to 5 V at least
void WaveformPanel::render(const Circuit& circuit, double currentTime)
{
    sf::RenderTexture& target = plot->getRenderTexture();
    tgui::Vector2f size = plot->getSize();

    if (size.x < 50.0f || size.y < 40.0f)
    {
        return;
    }

    target.setView(target.getDefaultView());
    plot->clear(sf::Color(20, 23, 29));

    const float left = 56.0f;
    const float right = size.x - 190.0f;
    const float top = 10.0f;
    const float bottom = size.y - 26.0f;
    double startTime = max(0.0, currentTime - window_seconds);
    double endTime = max(window_seconds, currentTime);

    double lowest = 0.0;
    double highest = 5.0;

    for (int p = 0; p < circuit.getProbeCount(); p++)
    {
        lowest = min(lowest, circuit.getProbeAt(p)->getMinimum());
        highest = max(highest, circuit.getProbeAt(p)->getMaximum());
    }

    highest += 0.5;
    lowest = lowest < 0.0 ? lowest - 0.5 : lowest;

    auto toX = [&](double time) { return left + (float)((time - startTime) / (endTime - startTime)) * (right - left); };
    auto toY = [&](double volts) { return bottom - (float)((volts - lowest) / (highest - lowest)) * (bottom - top); };

    // Voltage grid every volt (every 5 V for big ranges), time grid in tenths of the window
    double voltStep = (highest - lowest) > 15.0 ? 5.0 : 1.0;

    for (double volts = ceil(lowest / voltStep) * voltStep; volts <= highest; volts += voltStep)
    {
        drawThickLine(target, {left, toY(volts)}, {right, toY(volts)}, 1.0f, volts == 0.0 ? UiStyle::AXIS : sf::Color(40, 45, 55));
        drawText(target, font, formatValue(volts, "V"), {6.0f, toY(volts) - 8.0f}, 11, UiStyle::LABEL);
    }

    for (int tick = 0; tick <= 10; tick += 2)
    {
        double time = startTime + (endTime - startTime) * tick / 10.0;
        float x = toX(time);

        drawThickLine(target, {x, top}, {x, bottom}, 1.0f, sf::Color(40, 45, 55));
        drawText(target, font, formatTime(time), {x - 14.0f, bottom + 6.0f}, 11, UiStyle::LABEL);
    }

    drawThickLine(target, {left, top}, {left, bottom}, 1.0f, UiStyle::AXIS);

    if (circuit.getProbeCount() == 0)
    {
        drawText(target, font, "No probes yet: click a wire and press P (or use the Probe tool) to watch it here.",
                 {(left + right) / 2.0f, (top + bottom) / 2.0f}, 14, UiStyle::LABEL, true);
    }

    for (int p = 0; p < circuit.getProbeCount(); p++)
    {
        const Probe* probe = circuit.getProbeAt(p);
        sf::Color color = UiStyle::PROBE_COLORS[probe->getColorIndex() % 6];
        sf::VertexArray line(sf::PrimitiveType::LineStrip);
        sf::VertexArray shadow(sf::PrimitiveType::LineStrip);

        for (int i = 0; i < probe->getSampleCount(); i++)
        {
            double time = probe->getTime(i);

            if (time < startTime)
            {
                continue;
            }

            sf::Vector2f point = {toX(time), toY(probe->getVoltage(i))};

            line.append(sf::Vertex{point, color});
            shadow.append(sf::Vertex{point + sf::Vector2f(0.0f, 1.0f), color});
        }

        target.draw(shadow);
        target.draw(line);

        // Legend on the right: name, where it is, and the latest value
        float legendY = top + p * 30.0f;
        const Wire* wire = probe->getWire();

        drawThickLine(target, {right + 14.0f, legendY + 9.0f}, {right + 34.0f, legendY + 9.0f}, 3.0f, color);
        drawText(target, font, probe->getName() + "  " + formatValue(probe->getLatestVoltage(), "V"), {right + 40.0f, legendY}, 13, color);
        drawText(target, font, wire->getFromComponent()->getName() + " > " + wire->getToComponent()->getName(), {right + 40.0f, legendY + 15.0f}, 10, UiStyle::LABEL);
    }

    plot->display();
}
