// Author: Hatim Shabbir (Member B)
#include "SourceView.h"
#include "VoltageSource.h"
#include "Constants.h"
#include "DrawHelper.h"
#include "ValueFormatter.h"
#include "UiStyle.h"

using namespace std;

SourceView::SourceView(VoltageSource* givenSource, const SpriteLibrary& givenLibrary) : ComponentView(givenSource, givenLibrary), source(givenSource)
{
}

string SourceView::spriteKey() const
{
    if (source->getWaveformType() == Constants::WAVE_SQUARE)
    {
        return "src_square";
    }

    return source->getWaveformType() == Constants::WAVE_SINE ? "src_sine" : "src_dc";
}

void SourceView::drawDetails(sf::RenderTarget& target, const sf::Font& font) const
{
    sf::FloatRect bounds = getBounds();
    string valueText = source->getWaveformType() == Constants::WAVE_DC ? ValueFormatter::format(source->getOffset(), "V") : ValueFormatter::format(source->getFrequency(), "Hz");
    float left = bounds.position.x + bounds.size.x * 0.62f;

    DrawHelper::drawText(target, font, valueText, {left, bounds.position.y + bounds.size.y * 0.42f}, 12, UiStyle::LABEL);
    DrawHelper::drawText(target, font, ValueFormatter::format(source->getOutputVoltage(), "V"), {left, bounds.position.y + bounds.size.y * 0.42f + 16.0f}, 11, UiStyle::VALUE_TEXT);
}
