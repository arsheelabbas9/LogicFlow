#ifndef SPRITELIBRARY_H
#define SPRITELIBRARY_H

#include <SFML/Graphics.hpp>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace std;

// One picture and where its pins are, all in world units (half the texture size)
struct SpriteInfo
{
    sf::Texture texture;
    string file_path;
    sf::Vector2f size;
    vector<sf::Vector2f> inputs;
    bool has_output = false;
    sf::Vector2f output;
    bool tinted = true;
};

// Loads every sprite listed in assets/sprites/sprites.txt once, the views borrow them
class SpriteLibrary
{
    private:
        map<string, unique_ptr<SpriteInfo>> sprites;
        string last_error;

    public:
        SpriteLibrary();
        SpriteLibrary(const string& spriteFolder);
        bool load(const string& spriteFolder);
        const SpriteInfo* get(const string& key) const;
        string getLastError() const;
        int getCount() const;
};

#endif
