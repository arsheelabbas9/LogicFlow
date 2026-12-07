// Author: Hatim Shabbir (Member B)
#include "SpriteInfo.h"

SpriteInfo::SpriteInfo() : SpriteInfo("", {0.0f, 0.0f}, true)
{
}

SpriteInfo::SpriteInfo(const string& givenPath, sf::Vector2f givenSize, bool givenTinted)
    : file_path(givenPath), size(givenSize), has_output(false), output(0.0f, 0.0f), tinted(givenTinted)
{
}
