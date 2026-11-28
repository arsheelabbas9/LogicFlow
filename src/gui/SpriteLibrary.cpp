#include "SpriteLibrary.h"
#include <fstream>
#include <sstream>

using namespace std;

// The texture is twice the world size so parts stay sharp when zoomed in
static const float WORLD_SCALE = 0.5f;

SpriteLibrary::SpriteLibrary() : last_error("")
{
}

SpriteLibrary::SpriteLibrary(const string& spriteFolder) : last_error("")
{
    load(spriteFolder);
}

// Reads "x,y" into a point in world units
static bool readPoint(const string& text, sf::Vector2f& point)
{
    float x = 0.0f;
    float y = 0.0f;
    char comma = 0;
    istringstream pointStream(text);

    if (!(pointStream >> x >> comma >> y) || comma != ',')
    {
        return false;
    }

    point = {x * WORLD_SCALE, y * WORLD_SCALE};
    return true;
}

// Line format: key file width height tint inputs output, inputs are "x,y;x,y" or "-"
bool SpriteLibrary::load(const string& spriteFolder)
{
    ifstream listFile((spriteFolder + "/sprites.txt").c_str());

    if (!listFile.is_open())
    {
        last_error = "Could not find " + spriteFolder + "/sprites.txt. Run LogicFlow from its project folder.";
        return false;
    }

    string lineText = "";

    while (getline(listFile, lineText))
    {
        if (lineText.empty() || lineText[0] == '#')
        {
            continue;
        }

        istringstream lineStream(lineText);
        string key = "";
        string file = "";
        float width = 0.0f;
        float height = 0.0f;
        int tint = 1;
        string inputText = "";
        string outputText = "";

        if (!(lineStream >> key >> file >> width >> height >> tint >> inputText >> outputText))
        {
            last_error = "Bad line in sprites.txt: " + lineText;
            return false;
        }

        unique_ptr<SpriteInfo> info = make_unique<SpriteInfo>();

        info->file_path = spriteFolder + "/" + file;

        if (!info->texture.loadFromFile(info->file_path))
        {
            last_error = "Could not load " + info->file_path;
            return false;
        }

        info->texture.setSmooth(true);
        info->size = {width * WORLD_SCALE, height * WORLD_SCALE};
        info->tinted = tint == 1;

        if (inputText != "-")
        {
            istringstream inputStream(inputText);
            string pointText = "";

            while (getline(inputStream, pointText, ';'))
            {
                sf::Vector2f point;

                if (readPoint(pointText, point))
                {
                    info->inputs.push_back(point);
                }
            }
        }

        info->has_output = outputText != "-" && readPoint(outputText, info->output);
        sprites[key] = move(info);
    }

    last_error = "";
    return true;
}

const SpriteInfo* SpriteLibrary::get(const string& key) const
{
    auto found = sprites.find(key);

    return found == sprites.end() ? nullptr : found->second.get();
}

string SpriteLibrary::getLastError() const
{
    return last_error;
}

int SpriteLibrary::getCount() const
{
    return (int)sprites.size();
}
