#ifndef CIRCUITCANVAS_H
#define CIRCUITCANVAS_H

#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>
#include <SFML/Graphics.hpp>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "ComponentView.h"

using namespace std;

class Circuit;
class Component;
class Wire;
class Probe;
class SpriteLibrary;
class SoundPlayer;
struct PartInfo;

// The schematic editor: draws the circuit and turns mouse actions into circuit changes
// It changes the circuit only through Circuit's public methods; every change that should be
// undoable is reported through onEdit with a snapshot of the circuit from just before it
class CircuitCanvas
{
    public:
        using EditHandler = function<void(const string& snapshotBefore)>;
        using StatusHandler = function<void(const string& message, bool isError)>;
        using PlainHandler = function<void()>;

    private:
        enum class Mode { Idle, PressedPart, MovingPart, Wiring, Placing, Panning };

        Circuit& circuit;
        const SpriteLibrary& library;
        SoundPlayer& sounds;
        const sf::Font& font;
        tgui::CanvasSFML::Ptr canvas;
        map<const Component*, unique_ptr<ComponentView>> views;

        sf::Vector2f camera_centre;
        float zoom;
        Mode mode;
        Component* selected_part;
        Wire* selected_wire;
        Probe* selected_probe;
        Component* hovered_part;
        Wire* hovered_wire;
        sf::Vector2f mouse_world;
        sf::Vector2i mouse_pixel;
        sf::Vector2i press_pixel;
        sf::Vector2f part_start;
        string snapshot_before;
        bool wire_was_detached;
        Component* wire_part;
        PinSpot wire_pin;
        const PartInfo* placing_info;
        unique_ptr<Component> placing_part;
        unique_ptr<ComponentView> placing_view;
        bool placing_entered;
        bool probe_tool;
        float flow_clock;
        float flash_time;
        sf::Vector2f flash_point;

        EditHandler on_edit;
        PlainHandler on_toggle;
        PlainHandler on_selection;
        StatusHandler on_status;

        sf::Vector2f toWorld(sf::Vector2i windowPixel) const;
        ComponentView* viewOf(const Component* part) const;
        Component* partAt(sf::Vector2f worldPoint) const;
        Wire* wireAt(sf::Vector2f worldPoint) const;
        Probe* probeAt(sf::Vector2f worldPoint) const;
        bool pinAt(sf::Vector2f worldPoint, Component*& part, PinSpot& pin) const;
        vector<sf::Vector2f> wirePath(const Wire* wire) const;
        vector<sf::Vector2f> routePath(sf::Vector2f start, sf::Vector2f end) const;
        sf::Vector2f pathMiddle(const vector<sf::Vector2f>& path) const;
        static sf::Vector2f snap(sf::Vector2f point);
        float pinRadius() const;

        void pressLeft();
        void releaseLeft(bool overCanvas);
        void moveMouse(bool overCanvas);
        void finishWire();
        void placePart();
        void select(Component* part, Wire* wire, Probe* probe);
        void report(const string& message, bool isError);
        void flashError(sf::Vector2f worldPoint, const string& message);

        void drawGrid(sf::RenderTarget& target) const;
        void drawWires(sf::RenderTarget& target) const;
        void drawProbes(sf::RenderTarget& target) const;
        void drawPinHints(sf::RenderTarget& target) const;

    public:
        CircuitCanvas(Circuit& givenCircuit, const SpriteLibrary& givenLibrary, SoundPlayer& givenSounds, const sf::Font& givenFont);
        CircuitCanvas(const CircuitCanvas& otherCanvas) = delete;
        CircuitCanvas& operator=(const CircuitCanvas& otherCanvas) = delete;
        tgui::CanvasSFML::Ptr getWidget() const;

        void setOnEdit(EditHandler handler);
        void setOnToggle(PlainHandler handler);
        void setOnSelection(PlainHandler handler);
        void setOnStatus(StatusHandler handler);

        void rebuildViews();
        void beginPlacement(const PartInfo& info);
        bool isPlacing() const;
        bool isBusy() const;
        void cancelAction();
        void setProbeTool(bool enabled);
        bool isProbeToolOn() const;

        Component* getSelectedPart() const;
        Wire* getSelectedWire() const;
        Probe* getSelectedProbe() const;
        void clearSelection();
        bool deleteSelection();
        bool addProbeToSelectedWire();

        void zoomBy(float factor);
        void resetView();
        void handleEvent(const sf::Event& event, bool overCanvas);
        void update(float realSeconds);
        void render();
};

#endif
