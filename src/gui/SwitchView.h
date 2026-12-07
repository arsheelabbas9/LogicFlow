#ifndef SWITCHVIEW_H
#define SWITCHVIEW_H

#include "ComponentView.h"

class InputSwitch;

// Author: Hatim Shabbir (Member B)
class SwitchView : public ComponentView
{
    private:
        InputSwitch* input_switch;

    public:
        SwitchView(InputSwitch* givenSwitch, const SpriteLibrary& givenLibrary);
        string spriteKey() const override;
        void drawDetails(sf::RenderTarget& target, const sf::Font& font) const override;
        bool isClickable() const override;
        bool click() override;
};

#endif
