#ifndef LEDVIEW_H
#define LEDVIEW_H

#include "ComponentView.h"

class OutputLed;

// Author: Hatim Shabbir (Member B)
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
