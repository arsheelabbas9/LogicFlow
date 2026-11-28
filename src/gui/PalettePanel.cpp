#include "PalettePanel.h"
#include "SpriteLibrary.h"
#include "ComponentFactory.h"
#include "Component.h"
#include "ViewFactory.h"
#include "ComponentView.h"
#include <memory>

using namespace std;

// The sprite a part type uses, found by making a throw-away part and asking its view
static string iconPath(const PartInfo& info, const SpriteLibrary& library)
{
    unique_ptr<Component> sample(ComponentFactory::create(info, "icon"));

    if (sample == nullptr)
    {
        return "";
    }

    unique_ptr<ComponentView> view = ViewFactory::create(sample.get(), library);
    const SpriteInfo* sprite = library.get(view->spriteKey());

    return sprite == nullptr ? "" : sprite->file_path;
}

PalettePanel::PalettePanel(const SpriteLibrary& library) : panel(tgui::ScrollablePanel::create())
{
    panel->getRenderer()->setBackgroundColor(tgui::Color(30, 33, 41));
    panel->getHorizontalScrollbar()->setPolicy(tgui::Scrollbar::Policy::Never);

    const float itemWidth = 170.0f;
    const float itemHeight = 50.0f;
    float y = 8.0f;
    string currentCategory = "";

    for (const PartInfo& info : ComponentFactory::catalog())
    {
        if (info.category != currentCategory)
        {
            currentCategory = info.category;
            tgui::Label::Ptr header = tgui::Label::create(currentCategory);

            header->setPosition({10.0f, y + 4.0f});
            header->setTextSize(12);
            header->getRenderer()->setTextColor(tgui::Color(150, 160, 175));
            panel->add(header);
            y += 26.0f;
        }

        tgui::Panel::Ptr item = tgui::Panel::create({itemWidth, itemHeight});

        item->setPosition({6.0f, y});
        item->getRenderer()->setBackgroundColor(tgui::Color(40, 44, 54));
        item->getRenderer()->setRoundedBorderRadius(6);

        string path = iconPath(info, library);

        if (!path.empty())
        {
            tgui::Picture::Ptr picture = tgui::Picture::create(tgui::Texture(path));
            tgui::Vector2f size = picture->getSize();
            float scale = min(64.0f / size.x, 38.0f / size.y);

            picture->setSize({size.x * scale, size.y * scale});
            picture->setPosition({8.0f + (64.0f - size.x * scale) / 2.0f, (itemHeight - size.y * scale) / 2.0f});
            picture->setIgnoreMouseEvents(true);
            item->add(picture);
        }

        tgui::Label::Ptr label = tgui::Label::create(info.label);

        label->setPosition({82.0f, itemHeight / 2.0f - 9.0f});
        label->setTextSize(14);
        label->getRenderer()->setTextColor(tgui::Color(225, 230, 238));
        label->setIgnoreMouseEvents(true);
        item->add(label);

        // The palette entries live as long as the program, so keeping a pointer to one is safe
        const PartInfo* picked = &info;

        item->onMousePress([this, picked]() {
            if (on_pick)
            {
                on_pick(*picked);
            }
        });
        item->onMouseEnter([item]() { item->getRenderer()->setBackgroundColor(tgui::Color(58, 64, 78)); });
        item->onMouseLeave([item]() { item->getRenderer()->setBackgroundColor(tgui::Color(40, 44, 54)); });
        panel->add(item);
        y += itemHeight + 6.0f;
    }
}

tgui::ScrollablePanel::Ptr PalettePanel::getWidget() const
{
    return panel;
}

void PalettePanel::setOnPick(std::function<void(const PartInfo&)> handler)
{
    on_pick = handler;
}
