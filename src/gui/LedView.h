#ifndef LEDVIEW_H
#define LEDVIEW_H

#include "ComponentView.h"

class OutputLed;

// An LED: grey when off, green with a soft glow when its input reads as 1
class LedView : public ComponentView
{
    private:
        OutputLed* led;

    public:
        LedView(OutputLed* givenLed, const SpriteLibrary& givenLibrary);
        string spriteKey() const override;
        void drawDetails(sf::RenderTarget& target, const sf::Font& font) const override;
};

#endif
