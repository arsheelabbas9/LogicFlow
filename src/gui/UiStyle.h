#ifndef UISTYLE_H
#define UISTYLE_H

#include <SFML/Graphics/Color.hpp>

// Colours and sizes of the canvas drawing, in one place so the look can be changed easily
// These are constants (constexpr), not variables
namespace UiStyle
{
    constexpr sf::Color BACKGROUND(24, 27, 34);
    constexpr sf::Color GRID_DOT(52, 58, 70);
    constexpr sf::Color PART_LINE(214, 222, 232);
    constexpr sf::Color PART_HOVER(255, 255, 255);
    constexpr sf::Color SELECTED(255, 204, 64);
    constexpr sf::Color LABEL(150, 160, 175);
    constexpr sf::Color VALUE_TEXT(120, 200, 255);
    constexpr sf::Color WIRE_LOW(70, 92, 84);
    constexpr sf::Color WIRE_HIGH(80, 230, 120);
    constexpr sf::Color WIRE_PREVIEW(255, 204, 64);
    constexpr sf::Color PIN_FREE(120, 130, 145);
    constexpr sf::Color PIN_TARGET(255, 204, 64);
    constexpr sf::Color ERROR_FLASH(255, 90, 90);
    constexpr sf::Color PANEL_BACKGROUND(30, 33, 41);
    constexpr sf::Color AXIS(90, 98, 112);

    // One colour per probe, in probe order
    constexpr sf::Color PROBE_COLORS[6] = {sf::Color(255, 196, 0), sf::Color(64, 196, 255), sf::Color(255, 105, 180),
                                           sf::Color(140, 255, 110), sf::Color(200, 150, 255), sf::Color(255, 140, 70)};

    constexpr float GRID = 20.0f;
    constexpr float WIRE_THICKNESS = 3.0f;
    constexpr float PIN_RADIUS = 4.5f;
    constexpr float PIN_HIT_RADIUS = 11.0f;
    constexpr float WIRE_HIT_DISTANCE = 6.0f;
    constexpr unsigned int LABEL_SIZE = 13;
}

#endif
