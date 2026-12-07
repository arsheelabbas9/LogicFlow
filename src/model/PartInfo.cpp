// Author: Arsheel Abbas (Member A)
#include "PartInfo.h"

PartInfo::PartInfo() : type_word(""), label(""), category(""), name_prefix("")
{
}

PartInfo::PartInfo(const string& givenTypeWord, const string& givenLabel, const string& givenCategory, const string& givenPrefix)
    : type_word(givenTypeWord), label(givenLabel), category(givenCategory), name_prefix(givenPrefix)
{
}
