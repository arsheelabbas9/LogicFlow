#ifndef DRAWHELPERS_H
#define DRAWHELPERS_H

#include <SFML/Graphics.hpp>
#include <string>

using namespace std;

// Small drawing tools SFML does not have: lines with a thickness, dots and text in one call
void drawThickLine(sf::RenderTarget& target, sf::Vector2f from, sf::Vector2f to, float thickness, sf::Color color);
void drawDot(sf::RenderTarget& target, sf::Vector2f centre, float radius, sf::Color fill, sf::Color outline = sf::Color::Transparent, float outlineThickness = 0.0f);
void drawText(sf::RenderTarget& target, const sf::Font& font, const string& text, sf::Vector2f position, unsigned int size, sf::Color color, bool centred = false);
float distanceToSegment(sf::Vector2f point, sf::Vector2f from, sf::Vector2f to);
sf::Color blendColor(sf::Color from, sf::Color to, float amount);

#endif
