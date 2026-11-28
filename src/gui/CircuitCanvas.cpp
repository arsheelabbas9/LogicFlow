#include "CircuitCanvas.h"
#include "ViewFactory.h"
#include "SpriteLibrary.h"
#include "SoundPlayer.h"
#include "DrawHelpers.h"
#include "UiStyle.h"
#include "Circuit.h"
#include "CircuitFile.h"
#include "Component.h"
#include "ComponentFactory.h"
#include "Wire.h"
#include "Probe.h"
#include "Constants.h"
#include <cmath>
#include <algorithm>

using namespace std;

CircuitCanvas::CircuitCanvas(Circuit& givenCircuit, const SpriteLibrary& givenLibrary, SoundPlayer& givenSounds, const sf::Font& givenFont)
    : circuit(givenCircuit), library(givenLibrary), sounds(givenSounds), font(givenFont), canvas(tgui::CanvasSFML::create()),
      camera_centre(400.0f, 260.0f), zoom(1.0f), mode(Mode::Idle), selected_part(nullptr), selected_wire(nullptr), selected_probe(nullptr),
      hovered_part(nullptr), hovered_wire(nullptr), mouse_world(0.0f, 0.0f), mouse_pixel(0, 0), press_pixel(0, 0), part_start(0.0f, 0.0f),
      snapshot_before(""), wire_was_detached(false), wire_part(nullptr), placing_info(nullptr), placing_entered(false), probe_tool(false),
      flow_clock(0.0f), flash_time(0.0f), flash_point(0.0f, 0.0f)
{
}

tgui::CanvasSFML::Ptr CircuitCanvas::getWidget() const
{
    return canvas;
}

void CircuitCanvas::setOnEdit(EditHandler handler)
{
    on_edit = handler;
}

void CircuitCanvas::setOnToggle(PlainHandler handler)
{
    on_toggle = handler;
}

void CircuitCanvas::setOnSelection(PlainHandler handler)
{
    on_selection = handler;
}

void CircuitCanvas::setOnStatus(StatusHandler handler)
{
    on_status = handler;
}

// ---------------- views and selection ----------------

// Needed after undo, redo and loading: every part is a new object then
void CircuitCanvas::rebuildViews()
{
    views.clear();
    mode = Mode::Idle;
    hovered_part = nullptr;
    hovered_wire = nullptr;
    wire_part = nullptr;
    select(nullptr, nullptr, nullptr);

    for (int i = 0; i < circuit.getComponentCount(); i++)
    {
        Component* part = circuit.getComponentAt(i);

        views[part] = ViewFactory::create(part, library);
    }
}

ComponentView* CircuitCanvas::viewOf(const Component* part) const
{
    auto found = views.find(part);

    return found == views.end() ? nullptr : found->second.get();
}

void CircuitCanvas::select(Component* part, Wire* wire, Probe* probe)
{
    selected_part = part;
    selected_wire = wire;
    selected_probe = probe;

    if (on_selection)
    {
        on_selection();
    }
}

void CircuitCanvas::clearSelection()
{
    select(nullptr, nullptr, nullptr);
}

Component* CircuitCanvas::getSelectedPart() const
{
    return selected_part;
}

Wire* CircuitCanvas::getSelectedWire() const
{
    return selected_wire;
}

Probe* CircuitCanvas::getSelectedProbe() const
{
    return selected_probe;
}

void CircuitCanvas::report(const string& message, bool isError)
{
    if (on_status)
    {
        on_status(message, isError);
    }
}

// A red ring where the mistake happened, the error sound and the reason in the status bar
void CircuitCanvas::flashError(sf::Vector2f worldPoint, const string& message)
{
    flash_point = worldPoint;
    flash_time = 0.5f;
    sounds.play("error");
    report(message, true);
}

// ---------------- geometry ----------------

sf::Vector2f CircuitCanvas::toWorld(sf::Vector2i windowPixel) const
{
    tgui::Vector2f widgetPosition = canvas->getAbsolutePosition();
    tgui::Vector2f widgetSize = canvas->getSize();
    sf::Vector2f local = {windowPixel.x - widgetPosition.x, windowPixel.y - widgetPosition.y};

    return camera_centre + (local - sf::Vector2f(widgetSize.x / 2.0f, widgetSize.y / 2.0f)) / zoom;
}

sf::Vector2f CircuitCanvas::snap(sf::Vector2f point)
{
    return {round(point.x / UiStyle::GRID) * UiStyle::GRID, round(point.y / UiStyle::GRID) * UiStyle::GRID};
}

// Pins stay easy to hit when zoomed out
float CircuitCanvas::pinRadius() const
{
    return UiStyle::PIN_HIT_RADIUS / min(1.0f, zoom);
}

// The top-most part under the point (parts added later are drawn on top)
Component* CircuitCanvas::partAt(sf::Vector2f worldPoint) const
{
    for (int i = circuit.getComponentCount() - 1; i >= 0; i--)
    {
        Component* part = circuit.getComponentAt(i);
        ComponentView* view = viewOf(part);

        if (view != nullptr && view->contains(worldPoint))
        {
            return part;
        }
    }

    return nullptr;
}

bool CircuitCanvas::pinAt(sf::Vector2f worldPoint, Component*& part, PinSpot& pin) const
{
    for (int i = circuit.getComponentCount() - 1; i >= 0; i--)
    {
        Component* candidate = circuit.getComponentAt(i);
        ComponentView* view = viewOf(candidate);

        if (view == nullptr)
        {
            continue;
        }

        PinSpot spot = view->pinAt(worldPoint, pinRadius());

        if (spot.found)
        {
            part = candidate;
            pin = spot;
            return true;
        }
    }

    return false;
}

// Square corners: out of the output to the right, across, and into the input from the left
vector<sf::Vector2f> CircuitCanvas::routePath(sf::Vector2f start, sf::Vector2f end) const
{
    if (end.x - start.x >= 30.0f)
    {
        float middleX = round((start.x + end.x) / 2.0f / 10.0f) * 10.0f;

        return {start, {middleX, start.y}, {middleX, end.y}, end};
    }

    // The input is behind the output: go out, around through the middle, and back in
    float outX = start.x + 20.0f;
    float inX = end.x - 20.0f;
    float middleY = (start.y + end.y) / 2.0f;

    if (fabs(start.y - end.y) < 30.0f)
    {
        middleY = max(start.y, end.y) + 50.0f;
    }

    return {start, {outX, start.y}, {outX, middleY}, {inX, middleY}, {inX, end.y}, end};
}

vector<sf::Vector2f> CircuitCanvas::wirePath(const Wire* wire) const
{
    ComponentView* fromView = viewOf(wire->getFromComponent());
    ComponentView* toView = viewOf(wire->getToComponent());

    if (fromView == nullptr || toView == nullptr)
    {
        return {};
    }

    return routePath(fromView->outputPinPosition(), toView->inputPinPosition(wire->getToPin()));
}

// Halfway along the wire by length, where its probe marker sits
sf::Vector2f CircuitCanvas::pathMiddle(const vector<sf::Vector2f>& path) const
{
    float total = 0.0f;

    for (size_t i = 1; i < path.size(); i++)
    {
        sf::Vector2f gap = path[i] - path[i - 1];

        total += sqrt(gap.x * gap.x + gap.y * gap.y);
    }

    float walked = 0.0f;

    for (size_t i = 1; i < path.size(); i++)
    {
        sf::Vector2f gap = path[i] - path[i - 1];
        float length = sqrt(gap.x * gap.x + gap.y * gap.y);

        if (walked + length >= total / 2.0f && length > 0.0f)
        {
            return path[i - 1] + gap * ((total / 2.0f - walked) / length);
        }

        walked += length;
    }

    return path.empty() ? sf::Vector2f(0.0f, 0.0f) : path[0];
}

Wire* CircuitCanvas::wireAt(sf::Vector2f worldPoint) const
{
    float tolerance = UiStyle::WIRE_HIT_DISTANCE / min(1.0f, zoom);

    for (int w = circuit.getWireCount() - 1; w >= 0; w--)
    {
        vector<sf::Vector2f> path = wirePath(circuit.getWireAt(w));

        for (size_t i = 1; i < path.size(); i++)
        {
            if (distanceToSegment(worldPoint, path[i - 1], path[i]) <= tolerance)
            {
                return circuit.getWireAt(w);
            }
        }
    }

    return nullptr;
}

Probe* CircuitCanvas::probeAt(sf::Vector2f worldPoint) const
{
    for (int p = 0; p < circuit.getProbeCount(); p++)
    {
        sf::Vector2f marker = pathMiddle(wirePath(circuit.getProbeAt(p)->getWire())) + sf::Vector2f(0.0f, -16.0f);
        sf::Vector2f gap = worldPoint - marker;

        if (sqrt(gap.x * gap.x + gap.y * gap.y) <= 13.0f)
        {
            return circuit.getProbeAt(p);
        }
    }

    return nullptr;
}

// ---------------- placing parts ----------------

// Called by the palette: a see-through part follows the mouse until it is dropped on the canvas
void CircuitCanvas::beginPlacement(const PartInfo& info)
{
    cancelAction();
    placing_info = &info;
    placing_part.reset(ComponentFactory::create(info, "preview"));

    if (placing_part == nullptr)
    {
        placing_info = nullptr;
        return;
    }

    placing_view = ViewFactory::create(placing_part.get(), library);
    placing_entered = false;
    mode = Mode::Placing;
    report("Drop the " + info.label + " on the canvas (Esc or right-click cancels).", false);
}

bool CircuitCanvas::isPlacing() const
{
    return mode == Mode::Placing;
}

// True while the mouse is in the middle of something, the window then keeps sending mouse events here
bool CircuitCanvas::isBusy() const
{
    return mode != Mode::Idle;
}

void CircuitCanvas::placePart()
{
    sf::Vector2f size = placing_view->getBounds().size;
    sf::Vector2f topLeft = snap(mouse_world - size / 2.0f);
    string before = CircuitFile::toText(circuit);
    Component* part = ComponentFactory::create(*placing_info, circuit.suggestName(placing_info->name_prefix));

    part->setPosition(topLeft.x, topLeft.y);

    if (!circuit.addComponent(part))
    {
        delete part;
        flashError(mouse_world, circuit.getLastError());
        return;
    }

    views[part] = ViewFactory::create(part, library);
    sounds.play("place");
    report("Placed " + part->getName() + ". Drag from a pin to wire it.", false);

    if (on_edit)
    {
        on_edit(before);
    }

    select(part, nullptr, nullptr);
}

// Esc: stops placing, wiring or dragging; a detached wire end that was being moved is dropped
void CircuitCanvas::cancelAction()
{
    if (mode == Mode::Wiring && wire_was_detached && on_edit)
    {
        on_edit(snapshot_before);
    }

    if (mode == Mode::MovingPart && selected_part != nullptr)
    {
        selected_part->setPosition(part_start.x, part_start.y);
    }

    placing_view.reset();
    placing_part.reset();
    placing_info = nullptr;
    wire_part = nullptr;
    wire_was_detached = false;
    mode = Mode::Idle;
}

void CircuitCanvas::setProbeTool(bool enabled)
{
    probe_tool = enabled;
    report(enabled ? "Probe tool: click any wire to watch its signal in the waveform panel." : "Probe tool off.", false);
}

bool CircuitCanvas::isProbeToolOn() const
{
    return probe_tool;
}

// ---------------- editing ----------------

bool CircuitCanvas::deleteSelection()
{
    string before = CircuitFile::toText(circuit);
    string what = "";

    if (selected_probe != nullptr)
    {
        what = selected_probe->getName();
        circuit.removeProbe(selected_probe);
    }
    else if (selected_wire != nullptr)
    {
        what = "the wire";
        circuit.removeWire(selected_wire);
    }
    else if (selected_part != nullptr)
    {
        what = selected_part->getName();
        Component* gone = selected_part;

        views.erase(gone);
        circuit.removeComponent(gone);
    }
    else
    {
        return false;
    }

    select(nullptr, nullptr, nullptr);
    sounds.play("delete");
    report("Deleted " + what + ".", false);

    if (on_edit)
    {
        on_edit(before);
    }

    return true;
}

bool CircuitCanvas::addProbeToSelectedWire()
{
    if (selected_wire == nullptr)
    {
        report("Select a wire first, then add a probe to it.", true);
        sounds.play("error");
        return false;
    }

    string before = CircuitFile::toText(circuit);
    Probe* probe = circuit.addProbe(selected_wire);

    if (probe == nullptr)
    {
        flashError(mouse_world, circuit.getLastError());
        return false;
    }

    sounds.play("connect");
    report("Added probe " + probe->getName() + ". Its signal appears in the waveform panel.", false);

    if (on_edit)
    {
        on_edit(before);
    }

    select(nullptr, nullptr, probe);
    return true;
}

// ---------------- mouse ----------------

void CircuitCanvas::handleEvent(const sf::Event& event, bool overCanvas)
{
    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        sf::Vector2i previousPixel = mouse_pixel;

        mouse_pixel = moved->position;
        mouse_world = toWorld(mouse_pixel);

        if (mode == Mode::Panning)
        {
            camera_centre -= sf::Vector2f((float)(mouse_pixel.x - previousPixel.x), (float)(mouse_pixel.y - previousPixel.y)) / zoom;
        }

        moveMouse(overCanvas);
    }
    else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        mouse_pixel = pressed->position;
        mouse_world = toWorld(mouse_pixel);

        if (!overCanvas)
        {
            return;
        }

        if (pressed->button == sf::Mouse::Button::Left)
        {
            pressLeft();
        }
        else if (pressed->button == sf::Mouse::Button::Right || pressed->button == sf::Mouse::Button::Middle)
        {
            if (mode == Mode::Placing || mode == Mode::Wiring)
            {
                cancelAction();
                report("Cancelled.", false);
            }
            else
            {
                mode = Mode::Panning;
            }
        }
    }
    else if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>())
    {
        mouse_pixel = released->position;
        mouse_world = toWorld(mouse_pixel);

        if (released->button == sf::Mouse::Button::Left)
        {
            releaseLeft(overCanvas);
        }
        else if (mode == Mode::Panning)
        {
            mode = Mode::Idle;
        }
    }
    else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        if (overCanvas)
        {
            mouse_pixel = wheel->position;
            sf::Vector2f before = toWorld(mouse_pixel);

            zoom = max(0.35f, min(3.0f, zoom * pow(1.12f, wheel->delta)));
            camera_centre += before - toWorld(mouse_pixel);
            mouse_world = toWorld(mouse_pixel);
        }
    }
}

// Order of what a press can mean: placing, a pin, a probe marker, a part, a wire, empty space
void CircuitCanvas::pressLeft()
{
    press_pixel = mouse_pixel;

    if (mode == Mode::Placing)
    {
        placing_entered = true;
        return;
    }

    Component* pinPart = nullptr;
    PinSpot pin;

    if (pinAt(mouse_world, pinPart, pin))
    {
        snapshot_before = CircuitFile::toText(circuit);
        wire_was_detached = false;
        Wire* existing = pin.is_output ? nullptr : circuit.findWireInto(pinPart, pin.index);

        // Grabbing a connected input picks up the end of its wire, so it can be moved or dropped
        if (existing != nullptr)
        {
            wire_part = existing->getFromComponent();
            wire_pin = {true, true, 0};
            circuit.removeWire(existing);
            wire_was_detached = true;
            report("Moving a wire end: drop it on another input, or on empty space to delete it.", false);
        }
        else
        {
            wire_part = pinPart;
            wire_pin = pin;
            report(pin.is_output ? "Drag to an input pin to connect." : "Drag to an output pin to connect.", false);
        }

        select(nullptr, nullptr, nullptr);
        mode = Mode::Wiring;
        return;
    }

    Probe* probe = probeAt(mouse_world);

    if (probe != nullptr)
    {
        select(nullptr, nullptr, probe);
        return;
    }

    Component* part = partAt(mouse_world);

    if (part != nullptr)
    {
        snapshot_before = CircuitFile::toText(circuit);
        part_start = {(float)part->getX(), (float)part->getY()};
        select(part, nullptr, nullptr);
        mode = Mode::PressedPart;
        return;
    }

    Wire* wire = wireAt(mouse_world);

    if (wire != nullptr)
    {
        select(nullptr, wire, nullptr);

        if (probe_tool)
        {
            addProbeToSelectedWire();
        }

        return;
    }

    select(nullptr, nullptr, nullptr);
    mode = Mode::Panning;
}

void CircuitCanvas::moveMouse(bool overCanvas)
{
    if (mode == Mode::Placing && overCanvas)
    {
        placing_entered = true;
    }

    if (mode == Mode::PressedPart)
    {
        sf::Vector2i drag = mouse_pixel - press_pixel;

        if (abs(drag.x) + abs(drag.y) > 4)
        {
            mode = Mode::MovingPart;
        }
    }

    if (mode == Mode::MovingPart && selected_part != nullptr)
    {
        sf::Vector2f pressWorld = toWorld(press_pixel);
        sf::Vector2f target = snap(part_start + (mouse_world - pressWorld));

        selected_part->setPosition(target.x, target.y);
    }

    hovered_part = mode == Mode::Idle ? partAt(mouse_world) : nullptr;
    hovered_wire = (mode == Mode::Idle && hovered_part == nullptr) ? wireAt(mouse_world) : nullptr;
}

void CircuitCanvas::releaseLeft(bool overCanvas)
{
    if (mode == Mode::Placing)
    {
        if (overCanvas)
        {
            placePart();
            cancelAction();
        }
        else if (placing_entered)
        {
            cancelAction();
            report("Cancelled: drop parts on the canvas.", false);
        }

        return;
    }

    if (mode == Mode::Wiring)
    {
        finishWire();
        return;
    }

    if (mode == Mode::PressedPart)
    {
        ComponentView* view = viewOf(selected_part);

        mode = Mode::Idle;

        if (view != nullptr && view->isClickable() && view->click())
        {
            sounds.play("toggle");

            if (on_toggle)
            {
                on_toggle();
            }
        }

        return;
    }

    if (mode == Mode::MovingPart)
    {
        mode = Mode::Idle;

        if (selected_part != nullptr && (selected_part->getX() != part_start.x || selected_part->getY() != part_start.y) && on_edit)
        {
            on_edit(snapshot_before);
        }

        return;
    }

    mode = Mode::Idle;
}

// The wire can be drawn either way: output to input, or input to output
void CircuitCanvas::finishWire()
{
    Component* endPart = nullptr;
    PinSpot endPin;
    bool onPin = pinAt(mouse_world, endPart, endPin);
    bool detached = wire_was_detached;

    mode = Mode::Idle;
    wire_was_detached = false;

    if (!onPin || endPin.is_output == wire_pin.is_output)
    {
        if (detached)
        {
            sounds.play("delete");
            report("Wire removed.", false);

            if (on_edit)
            {
                on_edit(snapshot_before);
            }
        }
        else if (onPin)
        {
            flashError(mouse_world, wire_pin.is_output ? "Wires go from an output to an input." : "Wires go from an input to an output.");
        }
        else
        {
            report("Cancelled: drop the wire on a pin.", false);
        }

        wire_part = nullptr;
        return;
    }

    Component* fromPart = wire_pin.is_output ? wire_part : endPart;
    Component* toPart = wire_pin.is_output ? endPart : wire_part;
    int toPin = wire_pin.is_output ? endPin.index : wire_pin.index;
    Wire* newWire = circuit.connect(fromPart, toPart, toPin);

    wire_part = nullptr;

    if (newWire == nullptr)
    {
        flashError(mouse_world, circuit.getLastError());

        // A moved wire end that cannot go there is not lost: undo the detach
        if (detached && on_edit)
        {
            on_edit(snapshot_before);
        }

        return;
    }

    sounds.play("connect");
    report("Connected " + fromPart->getName() + " to " + toPart->getName() + " input " + to_string(toPin) + ".", false);

    if (on_edit)
    {
        on_edit(snapshot_before);
    }
}

// ---------------- view ----------------

void CircuitCanvas::zoomBy(float factor)
{
    zoom = max(0.35f, min(3.0f, zoom * factor));
}

// Fits every part on screen
void CircuitCanvas::resetView()
{
    if (circuit.isEmpty())
    {
        camera_centre = {400.0f, 260.0f};
        zoom = 1.0f;
        return;
    }

    sf::FloatRect total = viewOf(circuit.getComponentAt(0)) != nullptr ? viewOf(circuit.getComponentAt(0))->getBounds() : sf::FloatRect();
    float left = total.position.x;
    float top = total.position.y;
    float right = left + total.size.x;
    float bottom = top + total.size.y;

    for (int i = 1; i < circuit.getComponentCount(); i++)
    {
        ComponentView* view = viewOf(circuit.getComponentAt(i));

        if (view != nullptr)
        {
            sf::FloatRect bounds = view->getBounds();

            left = min(left, bounds.position.x);
            top = min(top, bounds.position.y);
            right = max(right, bounds.position.x + bounds.size.x);
            bottom = max(bottom, bounds.position.y + bounds.size.y);
        }
    }

    tgui::Vector2f widgetSize = canvas->getSize();

    camera_centre = {(left + right) / 2.0f, (top + bottom) / 2.0f};
    zoom = min(1.4f, min(widgetSize.x / (right - left + 160.0f), widgetSize.y / (bottom - top + 160.0f)));
    zoom = max(0.35f, zoom);
}

void CircuitCanvas::update(float realSeconds)
{
    flow_clock += realSeconds;

    if (flash_time > 0.0f)
    {
        flash_time = max(0.0f, flash_time - realSeconds);
    }
}

// ---------------- drawing ----------------

void CircuitCanvas::drawGrid(sf::RenderTarget& target) const
{
    sf::Vector2f viewSize = target.getView().getSize();
    sf::Vector2f topLeft = camera_centre - viewSize / 2.0f;
    float step = zoom < 0.6f ? UiStyle::GRID * 2.0f : UiStyle::GRID;
    sf::VertexArray dots(sf::PrimitiveType::Points);

    for (float x = floor(topLeft.x / step) * step; x < topLeft.x + viewSize.x; x += step)
    {
        for (float y = floor(topLeft.y / step) * step; y < topLeft.y + viewSize.y; y += step)
        {
            dots.append(sf::Vertex{{x, y}, UiStyle::GRID_DOT});
        }
    }

    target.draw(dots);
}

// Colour shows the voltage; wires carrying a 1 also have dots running along them
void CircuitCanvas::drawWires(sf::RenderTarget& target) const
{
    for (int w = 0; w < circuit.getWireCount(); w++)
    {
        const Wire* wire = circuit.getWireAt(w);
        vector<sf::Vector2f> path = wirePath(wire);
        double voltage = wire->getVoltage();
        float level = (float)max(0.0, min(1.0, voltage / HIGH_VOLTAGE));
        sf::Color color = blendColor(UiStyle::WIRE_LOW, UiStyle::WIRE_HIGH, level);
        float thickness = UiStyle::WIRE_THICKNESS;

        if (wire == selected_wire)
        {
            color = UiStyle::SELECTED;
            thickness += 1.5f;
        }
        else if (wire == hovered_wire)
        {
            color = blendColor(color, sf::Color::White, 0.35f);
        }

        if (voltage > THRESHOLD_VOLTAGE && wire != selected_wire)
        {
            for (size_t i = 1; i < path.size(); i++)
            {
                drawThickLine(target, path[i - 1], path[i], thickness + 5.0f, sf::Color(80, 230, 120, 40));
            }
        }

        for (size_t i = 1; i < path.size(); i++)
        {
            drawThickLine(target, path[i - 1], path[i], thickness, color);
        }

        for (size_t i = 1; i + 1 < path.size(); i++)
        {
            drawDot(target, path[i], thickness / 2.0f, color);
        }

        if (voltage > THRESHOLD_VOLTAGE)
        {
            const float spacing = 24.0f;
            float offset = fmod(flow_clock * 70.0f, spacing);
            float walked = 0.0f;

            for (size_t i = 1; i < path.size(); i++)
            {
                sf::Vector2f gap = path[i] - path[i - 1];
                float length = sqrt(gap.x * gap.x + gap.y * gap.y);

                for (float along = fmod(offset - walked, spacing); along < length; along += spacing)
                {
                    if (along >= 0.0f)
                    {
                        drawDot(target, path[i - 1] + gap * (along / length), 2.3f, sf::Color(220, 255, 230));
                    }
                }

                walked += length;
            }
        }
    }
}

void CircuitCanvas::drawProbes(sf::RenderTarget& target) const
{
    const SpriteInfo* meter = library.get("probe");

    for (int p = 0; p < circuit.getProbeCount(); p++)
    {
        const Probe* probe = circuit.getProbeAt(p);
        vector<sf::Vector2f> path = wirePath(probe->getWire());
        sf::Vector2f middle = pathMiddle(path);
        sf::Vector2f marker = middle + sf::Vector2f(0.0f, -16.0f);
        sf::Color color = UiStyle::PROBE_COLORS[probe->getColorIndex() % 6];

        drawThickLine(target, middle, marker, 1.5f, color);
        drawDot(target, marker, 12.0f, UiStyle::BACKGROUND, probe == selected_probe ? UiStyle::SELECTED : color, 2.0f);

        if (meter != nullptr)
        {
            sf::Sprite picture(meter->texture);

            picture.setOrigin({meter->texture.getSize().x / 2.0f, meter->texture.getSize().y / 2.0f});
            picture.setScale({0.42f, 0.42f});
            picture.setPosition(marker);
            picture.setColor(color);
            target.draw(picture);
        }

        drawText(target, font, probe->getName(), marker + sf::Vector2f(15.0f, -8.0f), 12, color);
    }
}

// While wiring, every pin the wire could end on gets a ring
void CircuitCanvas::drawPinHints(sf::RenderTarget& target) const
{
    if (mode == Mode::Wiring && wire_part != nullptr)
    {
        for (int i = 0; i < circuit.getComponentCount(); i++)
        {
            Component* part = circuit.getComponentAt(i);
            ComponentView* view = viewOf(part);

            if (view == nullptr || part == wire_part)
            {
                continue;
            }

            if (wire_pin.is_output)
            {
                for (int pin = 0; pin < part->countInputPins(); pin++)
                {
                    if (circuit.findWireInto(part, pin) == nullptr)
                    {
                        drawDot(target, view->inputPinPosition(pin), 7.0f, sf::Color::Transparent, UiStyle::PIN_TARGET, 2.0f);
                    }
                }
            }
            else if (part->hasOutput())
            {
                drawDot(target, view->outputPinPosition(), 7.0f, sf::Color::Transparent, UiStyle::PIN_TARGET, 2.0f);
            }
        }

        return;
    }

    Component* part = nullptr;
    PinSpot pin;

    if (mode == Mode::Idle && pinAt(mouse_world, part, pin))
    {
        ComponentView* view = viewOf(part);
        sf::Vector2f spot = pin.is_output ? view->outputPinPosition() : view->inputPinPosition(pin.index);

        drawDot(target, spot, 8.0f, sf::Color(255, 204, 64, 50), UiStyle::PIN_TARGET, 2.0f);
    }
}

void CircuitCanvas::render()
{
    sf::RenderTexture& target = canvas->getRenderTexture();
    tgui::Vector2f widgetSize = canvas->getSize();

    if (widgetSize.x < 2.0f || widgetSize.y < 2.0f)
    {
        return;
    }

    target.setView(sf::View(camera_centre, sf::Vector2f(widgetSize.x, widgetSize.y) / zoom));
    canvas->clear(UiStyle::BACKGROUND);
    drawGrid(target);
    drawWires(target);

    for (int i = 0; i < circuit.getComponentCount(); i++)
    {
        Component* part = circuit.getComponentAt(i);
        ComponentView* view = viewOf(part);

        if (view != nullptr)
        {
            view->draw(target, font, part == selected_part, part == hovered_part);
        }
    }

    drawProbes(target);
    drawPinHints(target);

    if (mode == Mode::Wiring && wire_part != nullptr)
    {
        ComponentView* view = viewOf(wire_part);
        sf::Vector2f start = wire_pin.is_output ? view->outputPinPosition() : view->inputPinPosition(wire_pin.index);
        vector<sf::Vector2f> path = wire_pin.is_output ? routePath(start, mouse_world) : routePath(mouse_world, start);

        for (size_t i = 1; i < path.size(); i++)
        {
            drawThickLine(target, path[i - 1], path[i], UiStyle::WIRE_THICKNESS, UiStyle::WIRE_PREVIEW);
        }
    }

    if (mode == Mode::Placing && placing_view != nullptr && placing_entered)
    {
        sf::Vector2f size = placing_view->getBounds().size;

        placing_view->drawGhost(target, snap(mouse_world - size / 2.0f));
    }

    if (flash_time > 0.0f)
    {
        float grow = (0.5f - flash_time) * 40.0f;

        drawDot(target, flash_point, 10.0f + grow, sf::Color::Transparent, sf::Color(255, 90, 90, (uint8_t)(flash_time * 500.0f)), 3.0f);
    }

    if (circuit.isEmpty() && mode != Mode::Placing)
    {
        target.setView(target.getDefaultView());
        drawText(target, font, "Drag a part from the palette on the left onto this canvas", {widgetSize.x / 2.0f, widgetSize.y / 2.0f - 14.0f}, 18, UiStyle::LABEL, true);
        drawText(target, font, "or open an example: File > Open example", {widgetSize.x / 2.0f, widgetSize.y / 2.0f + 14.0f}, 14, UiStyle::AXIS, true);
    }

    canvas->display();
}
