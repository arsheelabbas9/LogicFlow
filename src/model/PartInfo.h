#ifndef PARTINFO_H
#define PARTINFO_H

#include <string>

using namespace std;

// Author: Arsheel Abbas (Member A)
struct PartInfo
{
    string type_word;
    string label;
    string category;
    string name_prefix;

    PartInfo();
    PartInfo(const string& givenTypeWord, const string& givenLabel, const string& givenCategory, const string& givenPrefix);
};

#endif
