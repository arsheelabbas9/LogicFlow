#ifndef ANALOGVIEW_H
#define ANALOGVIEW_H

#include "ComponentView.h"

// Author: Hatim Shabbir (Member B)
class AnalogView : public ComponentView
{
    public:
        AnalogView(Component* givenPart, const SpriteLibrary& givenLibrary);
        string spriteKey() const override;
        void drawDetails(sf::RenderTarget& target, const sf::Font& font) const override;
};

#endif
