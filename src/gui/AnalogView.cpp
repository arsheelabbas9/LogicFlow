// Author: Hatim Shabbir (Member B)
#include "AnalogView.h"
#include "Component.h"
#include "RCFilter.h"
#include "DrawHelper.h"
#include "ValueFormatter.h"
#include "UiStyle.h"

using namespace std;

AnalogView::AnalogView(Component* givenPart, const SpriteLibrary& givenLibrary) : ComponentView(givenPart, givenLibrary)
{
}

string AnalogView::spriteKey() const
{
    return part->typeName() == "RC" ? "rc_filter" : "divider";
}

void AnalogView::drawDetails(sf::RenderTarget& target, const sf::Font& font) const
{
    sf::FloatRect bounds = getBounds();
    string values = "";
    RCFilter* filter = dynamic_cast<RCFilter*>(part);

    if (filter != nullptr)
    {
        values = ValueFormatter::format(filter->getResistance(), "\u03A9") + "  " + ValueFormatter::format(filter->getCapacitance(), "F") + "   RC " + ValueFormatter::formatTime(filter->getTimeConstant());
    }
    else
    {
        values = "R1 " + ValueFormatter::format(part->getParameter(0), "\u03A9") + "   R2 " + ValueFormatter::format(part->getParameter(1), "\u03A9");
    }

    DrawHelper::drawText(target, font, values, {bounds.position.x + bounds.size.x / 2.0f, bounds.position.y + bounds.size.y + 12.0f}, 11, UiStyle::LABEL, true);
    DrawHelper::drawText(target, font, ValueFormatter::format(part->getOutputVoltage(), "V"), {bounds.position.x + bounds.size.x - 34.0f, bounds.position.y - 2.0f}, 11, UiStyle::VALUE_TEXT);
}
