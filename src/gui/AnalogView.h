#ifndef ANALOGVIEW_H
#define ANALOGVIEW_H

#include "ComponentView.h"

// Voltage divider and RC filter: the schematic symbol with its values and output voltage
class AnalogView : public ComponentView
{
    public:
        AnalogView(Component* givenPart, const SpriteLibrary& givenLibrary);
        string spriteKey() const override;
        void drawDetails(sf::RenderTarget& target, const sf::Font& font) const override;
};

#endif
