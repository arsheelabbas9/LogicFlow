#ifndef UISTYLE_H
#define UISTYLE_H

#include <SFML/Graphics/Color.hpp>

// Author: Rushan Ali (Member C)
class UiStyle
{
    public:
        static constexpr sf::Color BACKGROUND = sf::Color(24, 27, 34);
        static constexpr sf::Color GRID_DOT = sf::Color(52, 58, 70);
        static constexpr sf::Color PART_LINE = sf::Color(214, 222, 232);
        static constexpr sf::Color PART_HOVER = sf::Color(255, 255, 255);
        static constexpr sf::Color SELECTED = sf::Color(255, 204, 64);
        static constexpr sf::Color LABEL = sf::Color(150, 160, 175);
        static constexpr sf::Color VALUE_TEXT = sf::Color(120, 200, 255);
        static constexpr sf::Color WIRE_LOW = sf::Color(70, 92, 84);
        static constexpr sf::Color WIRE_HIGH = sf::Color(80, 230, 120);
        static constexpr sf::Color WIRE_PREVIEW = sf::Color(255, 204, 64);
        static constexpr sf::Color PIN_FREE = sf::Color(120, 130, 145);
        static constexpr sf::Color PIN_TARGET = sf::Color(255, 204, 64);
        static constexpr sf::Color ERROR_FLASH = sf::Color(255, 90, 90);
        static constexpr sf::Color PANEL_BACKGROUND = sf::Color(30, 33, 41);
        static constexpr sf::Color AXIS = sf::Color(90, 98, 112);

        static constexpr float GRID = 20.0f;
        static constexpr float WIRE_THICKNESS = 3.0f;
        static constexpr float PIN_RADIUS = 4.5f;
        static constexpr float PIN_HIT_RADIUS = 11.0f;
        static constexpr float WIRE_HIT_DISTANCE = 6.0f;
        static constexpr unsigned int LABEL_SIZE = 13;
        static sf::Color probeColor(int index);
};

#endif
