#ifndef DRAWHELPER_H
#define DRAWHELPER_H

#include <SFML/Graphics.hpp>
#include <string>

using namespace std;

// Author: Rushan Ali (Member C)
class DrawHelper
{
    public:
        static void drawThickLine(sf::RenderTarget& target, sf::Vector2f from, sf::Vector2f to, float thickness, sf::Color color);
        static void drawDot(sf::RenderTarget& target, sf::Vector2f centre, float radius, sf::Color fill, sf::Color outline = sf::Color::Transparent, float outlineThickness = 0.0f);
        static void drawText(sf::RenderTarget& target, const sf::Font& font, const string& text, sf::Vector2f position, unsigned int size, sf::Color color, bool centred = false);
        static float distanceToSegment(sf::Vector2f point, sf::Vector2f from, sf::Vector2f to);
        static sf::Color blendColor(sf::Color from, sf::Color to, float amount);
};

#endif
