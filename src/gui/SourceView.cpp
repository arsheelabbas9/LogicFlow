#include "SourceView.h"
#include "VoltageSource.h"
#include "Constants.h"
#include "DrawHelpers.h"
#include "ValueText.h"
#include "UiStyle.h"

using namespace std;

SourceView::SourceView(VoltageSource* givenSource, const SpriteLibrary& givenLibrary) : ComponentView(givenSource, givenLibrary), source(givenSource)
{
}

string SourceView::spriteKey() const
{
    if (source->getWaveformType() == WAVE_SQUARE)
    {
        return "src_square";
    }

    return source->getWaveformType() == WAVE_SINE ? "src_sine" : "src_dc";
}

// Frequency for waves, level for DC, and the voltage right now
void SourceView::drawDetails(sf::RenderTarget& target, const sf::Font& font) const
{
    sf::FloatRect bounds = getBounds();
    string valueText = source->getWaveformType() == WAVE_DC ? formatValue(source->getOffset(), "V") : formatValue(source->getFrequency(), "Hz");
    float left = bounds.position.x + bounds.size.x * 0.62f;

    drawText(target, font, valueText, {left, bounds.position.y + bounds.size.y * 0.42f}, 12, UiStyle::LABEL);
    drawText(target, font, formatValue(source->getOutputVoltage(), "V"), {left, bounds.position.y + bounds.size.y * 0.42f + 16.0f}, 11, UiStyle::VALUE_TEXT);
}
