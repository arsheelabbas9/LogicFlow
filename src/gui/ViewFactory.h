#ifndef VIEWFACTORY_H
#define VIEWFACTORY_H

#include <memory>

using namespace std;

class Component;
class ComponentView;
class SpriteLibrary;

// Author: Hatim Shabbir (Member B)
class ViewFactory
{
    public:
        static unique_ptr<ComponentView> create(Component* part, const SpriteLibrary& library);
};

#endif
