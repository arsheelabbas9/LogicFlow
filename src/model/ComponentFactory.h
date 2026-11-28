#ifndef COMPONENTFACTORY_H
#define COMPONENTFACTORY_H

#include <string>
#include <vector>

using namespace std;

class Component;

// One entry of the parts palette: the word saved in files, the label shown, its group and the name prefix
struct PartInfo
{
    string type_word;
    string label;
    string category;
    string name_prefix;
};

// Factory pattern: the only place that knows every concrete part class
// The palette, the file loader and the tests ask it for a part by its type word,
// so adding a new part means changing this class only
class ComponentFactory
{
    public:
        static Component* create(const string& typeWord, const string& givenName);
        static Component* create(const PartInfo& info, const string& givenName);
        static const vector<PartInfo>& catalog();
        static const PartInfo* findInfo(const string& typeWord);
};

#endif
