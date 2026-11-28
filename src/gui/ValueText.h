#ifndef VALUETEXT_H
#define VALUETEXT_H

#include <string>

using namespace std;

// Engineering notation for the user: 4700 -> "4.7k", 0.000001 -> "1u"
// and the other way round, so a resistance can be typed as 4.7k
string formatValue(double value, const string& unit);
bool parseValue(const string& text, double& value);
string formatTime(double seconds);

#endif
