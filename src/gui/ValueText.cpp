#include "ValueText.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace std;

// Picks the prefix that keeps the number between 1 and 999
string formatValue(double value, const string& unit)
{
    const char* prefixes[] = {"p", "n", "u", "m", "", "k", "M", "G"};
    const double sizes[] = {1e-12, 1e-9, 1e-6, 1e-3, 1.0, 1e3, 1e6, 1e9};
    double size = fabs(value);
    int pick = 4;

    if (size > 0.0)
    {
        for (int i = 0; i < 8; i++)
        {
            if (size >= sizes[i] * 0.9995)
            {
                pick = i;
            }
        }
    }

    char buffer[64];

    snprintf(buffer, sizeof(buffer), "%.3g%s%s", value / sizes[pick], prefixes[pick], unit.c_str());
    return string(buffer);
}

// Accepts plain numbers and numbers ending in p n u m k M G
bool parseValue(const string& text, double& value)
{
    if (text.empty())
    {
        return false;
    }

    char* end = nullptr;
    double number = strtod(text.c_str(), &end);

    if (end == text.c_str())
    {
        return false;
    }

    string rest(end);
    double scale = 1.0;

    if (!rest.empty())
    {
        char suffix = rest[0];

        if (suffix == 'p') scale = 1e-12;
        else if (suffix == 'n') scale = 1e-9;
        else if (suffix == 'u') scale = 1e-6;
        else if (suffix == 'm') scale = 1e-3;
        else if (suffix == 'k' || suffix == 'K') scale = 1e3;
        else if (suffix == 'M') scale = 1e6;
        else if (suffix == 'G') scale = 1e9;
        else return false;

        if (rest.length() > 1)
        {
            return false;
        }
    }

    if (!isfinite(number * scale))
    {
        return false;
    }

    value = number * scale;
    return true;
}

string formatTime(double seconds)
{
    return formatValue(seconds, "s");
}
