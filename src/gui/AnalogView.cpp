#include "AnalogView.h"
#include "Component.h"
#include "RCFilter.h"
#include "DrawHelpers.h"
#include "ValueText.h"
#include "UiStyle.h"

using namespace std;

AnalogView::AnalogView(Component* givenPart, const SpriteLibrary& givenLibrary) : ComponentView(givenPart, givenLibrary)
{
}

string AnalogView::spriteKey() const
{
    return part->typeName() == "RC" ? "rc_filter" : "divider";
}

// The values go in one line under the symbol, the output voltage above the output lead
void AnalogView::drawDetails(sf::RenderTarget& target, const sf::Font& font) const
{
    sf::FloatRect bounds = getBounds();
    string values = "";
    RCFilter* filter = dynamic_cast<RCFilter*>(part);

    if (filter != nullptr)
    {
        values = formatValue(filter->getResistance(), "\u03A9") + "  " + formatValue(filter->getCapacitance(), "F") + "   RC " + formatTime(filter->getTimeConstant());
    }
    else
    {
        values = "R1 " + formatValue(part->getParameter(0), "\u03A9") + "   R2 " + formatValue(part->getParameter(1), "\u03A9");
    }

    drawText(target, font, values, {bounds.position.x + bounds.size.x / 2.0f, bounds.position.y + bounds.size.y + 12.0f}, 11, UiStyle::LABEL, true);
    drawText(target, font, formatValue(part->getOutputVoltage(), "V"), {bounds.position.x + bounds.size.x - 34.0f, bounds.position.y - 2.0f}, 11, UiStyle::VALUE_TEXT);
}
