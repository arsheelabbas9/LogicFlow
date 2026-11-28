#include "DrawHelpers.h"
#include <cmath>
#include <algorithm>

using namespace std;

// A rectangle as long as the line and as wide as the thickness, turned to the line's angle
void drawThickLine(sf::RenderTarget& target, sf::Vector2f from, sf::Vector2f to, float thickness, sf::Color color)
{
    sf::Vector2f direction = to - from;
    float length = sqrt(direction.x * direction.x + direction.y * direction.y);

    if (length < 0.01f)
    {
        return;
    }

    sf::RectangleShape bar({length + thickness, thickness});

    bar.setOrigin({thickness / 2.0f, thickness / 2.0f});
    bar.setPosition(from);
    bar.setRotation(sf::radians(atan2(direction.y, direction.x)));
    bar.setFillColor(color);
    target.draw(bar);
}

void drawDot(sf::RenderTarget& target, sf::Vector2f centre, float radius, sf::Color fill, sf::Color outline, float outlineThickness)
{
    sf::CircleShape dot(radius);

    dot.setOrigin({radius, radius});
    dot.setPosition(centre);
    dot.setFillColor(fill);
    dot.setOutlineColor(outline);
    dot.setOutlineThickness(outlineThickness);
    target.draw(dot);
}

void drawText(sf::RenderTarget& target, const sf::Font& font, const string& text, sf::Vector2f position, unsigned int size, sf::Color color, bool centred)
{
    sf::Text label(font, sf::String::fromUtf8(text.begin(), text.end()), size);

    label.setFillColor(color);

    if (centred)
    {
        sf::FloatRect bounds = label.getLocalBounds();

        label.setOrigin({bounds.position.x + bounds.size.x / 2.0f, bounds.position.y + bounds.size.y / 2.0f});
    }

    label.setPosition({round(position.x), round(position.y)});
    target.draw(label);
}

// Shortest distance from a point to a line segment, used to click on wires
float distanceToSegment(sf::Vector2f point, sf::Vector2f from, sf::Vector2f to)
{
    sf::Vector2f segment = to - from;
    float lengthSquared = segment.x * segment.x + segment.y * segment.y;
    float along = 0.0f;

    if (lengthSquared > 0.0f)
    {
        along = ((point.x - from.x) * segment.x + (point.y - from.y) * segment.y) / lengthSquared;
        along = max(0.0f, min(1.0f, along));
    }

    sf::Vector2f closest = from + segment * along;
    sf::Vector2f gap = point - closest;

    return sqrt(gap.x * gap.x + gap.y * gap.y);
}

sf::Color blendColor(sf::Color from, sf::Color to, float amount)
{
    float a = max(0.0f, min(1.0f, amount));

    return sf::Color((uint8_t)(from.r + (to.r - from.r) * a), (uint8_t)(from.g + (to.g - from.g) * a),
                     (uint8_t)(from.b + (to.b - from.b) * a), (uint8_t)(from.a + (to.a - from.a) * a));
}
