#include "ViewFactory.h"
#include "ComponentView.h"
#include "SwitchView.h"
#include "LedView.h"
#include "SourceView.h"
#include "AnalogView.h"
#include "InputSwitch.h"
#include "OutputLed.h"
#include "VoltageSource.h"
#include "VoltageDivider.h"
#include "RCFilter.h"

using namespace std;

unique_ptr<ComponentView> ViewFactory::create(Component* part, const SpriteLibrary& library)
{
    if (InputSwitch* inputSwitch = dynamic_cast<InputSwitch*>(part))
    {
        return make_unique<SwitchView>(inputSwitch, library);
    }

    if (OutputLed* led = dynamic_cast<OutputLed*>(part))
    {
        return make_unique<LedView>(led, library);
    }

    if (VoltageSource* source = dynamic_cast<VoltageSource*>(part))
    {
        return make_unique<SourceView>(source, library);
    }

    if (dynamic_cast<VoltageDivider*>(part) != nullptr || dynamic_cast<RCFilter*>(part) != nullptr)
    {
        return make_unique<AnalogView>(part, library);
    }

    // Every gate is drawn the same way, from its type word
    return make_unique<ComponentView>(part, library);
}
