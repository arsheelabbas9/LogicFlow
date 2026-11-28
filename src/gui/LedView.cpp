#include "LedView.h"
#include "OutputLed.h"
#include "DrawHelpers.h"
#include "ValueText.h"
#include "UiStyle.h"

using namespace std;

LedView::LedView(OutputLed* givenLed, const SpriteLibrary& givenLibrary) : ComponentView(givenLed, givenLibrary), led(givenLed)
{
}

string LedView::spriteKey() const
{
    return led->isLit() ? "led_on" : "led_off";
}

// The glow is drawn on top with a light additive colour, then the voltage underneath
void LedView::drawDetails(sf::RenderTarget& target, const sf::Font& font) const
{
    sf::FloatRect bounds = getBounds();
    sf::Vector2f centre = {bounds.position.x + bounds.size.x - bounds.size.y / 2.0f, bounds.position.y + bounds.size.y / 2.0f};

    if (led->isLit())
    {
        sf::CircleShape glow(bounds.size.y * 0.9f);

        glow.setOrigin({glow.getRadius(), glow.getRadius()});
        glow.setPosition(centre);
        glow.setFillColor(sf::Color(80, 230, 120, 45));
        target.draw(glow);
    }

    drawText(target, font, formatValue(led->getOutputVoltage(), "V"), {centre.x, bounds.position.y + bounds.size.y + 10.0f}, 11, UiStyle::VALUE_TEXT, true);
}
