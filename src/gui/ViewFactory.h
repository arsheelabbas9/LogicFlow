#ifndef VIEWFACTORY_H
#define VIEWFACTORY_H

#include <memory>

using namespace std;

class Component;
class ComponentView;
class SpriteLibrary;

// Factory for views: picks the view class that knows how to show a part
// The canvas never checks part types itself
class ViewFactory
{
    public:
        static unique_ptr<ComponentView> create(Component* part, const SpriteLibrary& library);
};

#endif
