// Author: Hatim Shabbir (Member B)
#include "SwitchView.h"
#include "InputSwitch.h"
#include "DrawHelper.h"

using namespace std;

SwitchView::SwitchView(InputSwitch* givenSwitch, const SpriteLibrary& givenLibrary) : ComponentView(givenSwitch, givenLibrary), input_switch(givenSwitch)
{
}

string SwitchView::spriteKey() const
{
    return input_switch->getState() ? "switch_on" : "switch_off";
}

void SwitchView::drawDetails(sf::RenderTarget& target, const sf::Font& font) const
{
    sf::FloatRect bounds = getBounds();
    sf::Vector2f centre = {bounds.position.x + 18.0f, bounds.position.y + bounds.size.y / 2.0f - 1.0f};

    DrawHelper::drawText(target, font, input_switch->getState() ? "1" : "0", centre, 20, input_switch->getState() ? sf::Color::White : sf::Color(90, 90, 90), true);
}

bool SwitchView::isClickable() const
{
    return true;
}

bool SwitchView::click()
{
    input_switch->toggle();
    return true;
}
