#ifndef SOUNDPLAYER_H
#define SOUNDPLAYER_H

#include <SFML/Audio.hpp>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace std;

// Plays the short interface sounds (place, connect, toggle, error ...)
// Several sounds can overlap; finished ones are dropped the next time a sound plays
class SoundPlayer
{
    private:
        map<string, sf::SoundBuffer> buffers;
        vector<unique_ptr<sf::Sound>> playing;
        bool muted;

    public:
        SoundPlayer();
        SoundPlayer(const string& soundFolder);
        int load(const string& soundFolder);
        void play(const string& key);
        void setMuted(bool givenMuted);
        bool isMuted() const;
};

#endif
