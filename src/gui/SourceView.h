#ifndef SOURCEVIEW_H
#define SOURCEVIEW_H

#include "ComponentView.h"

class VoltageSource;

// DC, clock and sine sources: the symbol for the waveform and its main value next to it
class SourceView : public ComponentView
{
    private:
        VoltageSource* source;

    public:
        SourceView(VoltageSource* givenSource, const SpriteLibrary& givenLibrary);
        string spriteKey() const override;
        void drawDetails(sf::RenderTarget& target, const sf::Font& font) const override;
};

#endif
