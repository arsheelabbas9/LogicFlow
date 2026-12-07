#ifndef PINSPOT_H
#define PINSPOT_H

// Author: Hatim Shabbir (Member B)
struct PinSpot
{
    bool found;
    bool is_output;
    int index;

    PinSpot();
    PinSpot(bool givenFound, bool givenIsOutput, int givenIndex);
};

#endif
