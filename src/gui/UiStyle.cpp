// Author: Rushan Ali (Member C)
#include "UiStyle.h"

sf::Color UiStyle::probeColor(int index)
{
    const sf::Color colors[6] = {sf::Color(255, 196, 0), sf::Color(64, 196, 255), sf::Color(255, 105, 180),
                                 sf::Color(140, 255, 110), sf::Color(200, 150, 255), sf::Color(255, 140, 70)};

    return colors[((index % 6) + 6) % 6];
}
