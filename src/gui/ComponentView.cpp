#include "ComponentView.h"
#include "SpriteLibrary.h"
#include "UiStyle.h"
#include "DrawHelpers.h"
#include "Component.h"
#include <cctype>
#include <cmath>

using namespace std;

ComponentView::ComponentView(Component* givenPart, const SpriteLibrary& givenLibrary) : part(givenPart), library(givenLibrary)
{
}

ComponentView::~ComponentView()
{
}

Component* ComponentView::getComponent() const
{
    return part;
}

const SpriteInfo* ComponentView::sprite() const
{
    return library.get(spriteKey());
}

sf::Vector2f ComponentView::origin() const
{
    return {(float)part->getX(), (float)part->getY()};
}

// Gates use "gate_" plus their type word, other parts override this
string ComponentView::spriteKey() const
{
    string key = "gate_";

    for (char letter : part->typeName())
    {
        key += (char)tolower((unsigned char)letter);
    }

    return key;
}

sf::FloatRect ComponentView::getBounds() const
{
    const SpriteInfo* info = sprite();
    sf::Vector2f size = info == nullptr ? sf::Vector2f(60.0f, 40.0f) : info->size;

    return sf::FloatRect(origin(), size);
}

bool ComponentView::contains(sf::Vector2f worldPoint) const
{
    return getBounds().contains(worldPoint);
}

sf::Vector2f ComponentView::inputPinPosition(int inputNumber) const
{
    const SpriteInfo* info = sprite();

    if (info == nullptr || inputNumber < 0 || inputNumber >= (int)info->inputs.size())
    {
        return origin();
    }

    return origin() + info->inputs[inputNumber];
}

sf::Vector2f ComponentView::outputPinPosition() const
{
    const SpriteInfo* info = sprite();

    if (info == nullptr || !info->has_output)
    {
        return origin();
    }

    return origin() + info->output;
}

// The closest pin within the radius, outputs win a tie
PinSpot ComponentView::pinAt(sf::Vector2f worldPoint, float radius) const
{
    PinSpot best;
    float bestDistance = radius;

    if (part->hasOutput())
    {
        sf::Vector2f gap = worldPoint - outputPinPosition();
        float distance = sqrt(gap.x * gap.x + gap.y * gap.y);

        if (distance <= bestDistance)
        {
            best = {true, true, 0};
            bestDistance = distance;
        }
    }

    for (int i = 0; i < part->countInputPins(); i++)
    {
        sf::Vector2f gap = worldPoint - inputPinPosition(i);
        float distance = sqrt(gap.x * gap.x + gap.y * gap.y);

        if (distance < bestDistance)
        {
            best = {true, false, i};
            bestDistance = distance;
        }
    }

    return best;
}

// The common drawing every part shares: sprite, selection box, pins, name, then the subclass details
void ComponentView::draw(sf::RenderTarget& target, const sf::Font& font, bool selected, bool hovered) const
{
    const SpriteInfo* info = sprite();
    sf::FloatRect bounds = getBounds();

    if (selected)
    {
        sf::RectangleShape box(bounds.size + sf::Vector2f(12.0f, 12.0f));

        box.setPosition(bounds.position - sf::Vector2f(6.0f, 6.0f));
        box.setFillColor(sf::Color(255, 204, 64, 22));
        box.setOutlineColor(UiStyle::SELECTED);
        box.setOutlineThickness(1.5f);
        target.draw(box);
    }

    if (info != nullptr)
    {
        sf::Sprite picture(info->texture);

        picture.setScale({0.5f, 0.5f});
        picture.setPosition(origin());

        if (info->tinted)
        {
            picture.setColor(selected ? UiStyle::SELECTED : (hovered ? UiStyle::PART_HOVER : UiStyle::PART_LINE));
        }

        target.draw(picture);
    }

    for (int i = 0; i < part->countInputPins(); i++)
    {
        bool high = part->getInputVoltage(i) > 2.5;

        drawDot(target, inputPinPosition(i), UiStyle::PIN_RADIUS, high ? UiStyle::WIRE_HIGH : UiStyle::PIN_FREE);
    }

    if (part->hasOutput())
    {
        drawDot(target, outputPinPosition(), UiStyle::PIN_RADIUS, part->isOutputHigh() ? UiStyle::WIRE_HIGH : UiStyle::PIN_FREE);
    }

    drawText(target, font, part->getName(), {bounds.position.x + bounds.size.x / 2.0f, bounds.position.y - 10.0f},
             UiStyle::LABEL_SIZE, selected ? UiStyle::SELECTED : UiStyle::LABEL, true);
    drawDetails(target, font);
}

// A see-through copy that follows the mouse while a part is being placed
void ComponentView::drawGhost(sf::RenderTarget& target, sf::Vector2f topLeft) const
{
    const SpriteInfo* info = sprite();

    if (info == nullptr)
    {
        return;
    }

    sf::Sprite picture(info->texture);

    picture.setScale({0.5f, 0.5f});
    picture.setPosition(topLeft);
    picture.setColor(sf::Color(255, 255, 255, 120));
    target.draw(picture);
}

// Plain gates have nothing extra to show
void ComponentView::drawDetails(sf::RenderTarget& target, const sf::Font& font) const
{
    (void)target;
    (void)font;
}

bool ComponentView::isClickable() const
{
    return false;
}

bool ComponentView::click()
{
    return false;
}
