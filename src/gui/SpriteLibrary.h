#ifndef SPRITELIBRARY_H
#define SPRITELIBRARY_H

#include <SFML/Graphics.hpp>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "SpriteInfo.h"

using namespace std;

// Author: Hatim Shabbir (Member B)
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
