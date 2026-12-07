// Author: Hatim Shabbir (Member B)
#include "PinSpot.h"

PinSpot::PinSpot() : PinSpot(false, false, 0)
{
}

PinSpot::PinSpot(bool givenFound, bool givenIsOutput, int givenIndex) : found(givenFound), is_output(givenIsOutput), index(givenIndex)
{
}
