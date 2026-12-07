#ifndef COMPONENTFACTORY_H
#define COMPONENTFACTORY_H

#include <string>
#include <vector>
#include "PartInfo.h"

using namespace std;

class Component;

// Author: Arsheel Abbas (Member A)
class ComponentFactory
{
    public:
        static Component* create(const string& typeWord, const string& givenName);
        static Component* create(const PartInfo& info, const string& givenName);
        static const vector<PartInfo>& catalog();
        static const PartInfo* findInfo(const string& typeWord);
};

#endif
