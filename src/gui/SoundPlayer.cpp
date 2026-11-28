#include "SoundPlayer.h"

using namespace std;

SoundPlayer::SoundPlayer() : muted(false)
{
}

SoundPlayer::SoundPlayer(const string& soundFolder) : muted(false)
{
    load(soundFolder);
}

// Loads every sound the program uses, a missing file is skipped (the program stays silent for it)
int SoundPlayer::load(const string& soundFolder)
{
    const string keys[] = {"place", "connect", "toggle", "error", "delete", "save", "click", "undo"};
    int loadedCount = 0;

    for (const string& key : keys)
    {
        sf::SoundBuffer buffer;

        if (buffer.loadFromFile(soundFolder + "/" + key + ".wav"))
        {
            buffers[key] = buffer;
            loadedCount++;
        }
    }

    return loadedCount;
}

void SoundPlayer::play(const string& key)
{
    if (muted)
    {
        return;
    }

    auto found = buffers.find(key);

    if (found == buffers.end())
    {
        return;
    }

    for (size_t i = 0; i < playing.size(); i++)
    {
        if (playing[i]->getStatus() == sf::Sound::Status::Stopped)
        {
            playing.erase(playing.begin() + i);
            i--;
        }
    }

    unique_ptr<sf::Sound> sound = make_unique<sf::Sound>(found->second);

    sound->setVolume(60.0f);
    sound->play();
    playing.push_back(move(sound));
}

void SoundPlayer::setMuted(bool givenMuted)
{
    muted = givenMuted;
}

bool SoundPlayer::isMuted() const
{
    return muted;
}
