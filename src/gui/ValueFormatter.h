#ifndef VALUEFORMATTER_H
#define VALUEFORMATTER_H

#include <string>

using namespace std;

// Author: Rushan Ali (Member C)
class ValueFormatter
{
    public:
        static string format(double value, const string& unit);
        static bool parse(const string& text, double& value);
        static string formatTime(double seconds);
};

#endif
