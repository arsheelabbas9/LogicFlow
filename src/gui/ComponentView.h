#ifndef COMPONENTVIEW_H
#define COMPONENTVIEW_H

#include <SFML/Graphics.hpp>
#include <string>
#include "PinSpot.h"

using namespace std;

class Component;
class SpriteLibrary;
struct SpriteInfo;

// Author: Hatim Shabbir (Member B)
class ComponentView
{
    protected:
        Component* part;
        const SpriteLibrary& library;
        const SpriteInfo* sprite() const;
        sf::Vector2f origin() const;

    public:
        ComponentView(Component* givenPart, const SpriteLibrary& givenLibrary);
        virtual ~ComponentView();
        Component* getComponent() const;
        sf::FloatRect getBounds() const;
        bool contains(sf::Vector2f worldPoint) const;
        sf::Vector2f inputPinPosition(int inputNumber) const;
        sf::Vector2f outputPinPosition() const;
        PinSpot pinAt(sf::Vector2f worldPoint, float radius) const;
        void draw(sf::RenderTarget& target, const sf::Font& font, bool selected, bool hovered) const;
        void drawGhost(sf::RenderTarget& target, sf::Vector2f topLeft) const;

        virtual string spriteKey() const;
        virtual void drawDetails(sf::RenderTarget& target, const sf::Font& font) const;
        virtual bool isClickable() const;
        virtual bool click();
};

#endif
