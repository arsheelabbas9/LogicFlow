#ifndef SPRITEINFO_H
#define SPRITEINFO_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

using namespace std;

// Author: Hatim Shabbir (Member B)
struct SpriteInfo
{
    sf::Texture texture;
    string file_path;
    sf::Vector2f size;
    vector<sf::Vector2f> inputs;
    bool has_output;
    sf::Vector2f output;
    bool tinted;

    SpriteInfo();
    SpriteInfo(const string& givenPath, sf::Vector2f givenSize, bool givenTinted);
};

#endif
