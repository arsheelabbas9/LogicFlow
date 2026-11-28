#ifndef LOGICFLOWAPP_H
#define LOGICFLOWAPP_H

#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>
#include <SFML/Graphics.hpp>
#include <functional>
#include <memory>
#include <string>
#include "CircuitDocument.h"
#include "SpriteLibrary.h"
#include "SoundPlayer.h"

using namespace std;

class SimulationEngine;
class CircuitCanvas;
class PalettePanel;
class PropertiesPanel;
class WaveformPanel;
class TruthTableWindow;
class Component;

// The window: lays out the panels, owns them, and joins them to the document and the engine
// Mediator: the panels never talk to each other, they tell the app and the app updates the rest
class LogicFlowApp
{
    private:
        string asset_folder;
        string example_folder;
        sf::RenderWindow window;
        tgui::Gui gui;
        sf::Font font;
        SpriteLibrary sprites;
        SoundPlayer sounds;
        CircuitDocument document;
        SimulationEngine* engine;

        unique_ptr<CircuitCanvas> canvas;
        unique_ptr<PalettePanel> palette;
        unique_ptr<PropertiesPanel> properties;
        unique_ptr<WaveformPanel> waveform;
        unique_ptr<TruthTableWindow> truth_window;

        tgui::MenuBar::Ptr menu;
        tgui::Button::Ptr run_button;
        tgui::ToggleButton::Ptr probe_button;
        tgui::ToggleButton::Ptr sound_button;
        tgui::Slider::Ptr speed_slider;
        tgui::Label::Ptr speed_label;
        tgui::Label::Ptr time_label;
        tgui::Label::Ptr status_label;
        tgui::Label::Ptr count_label;
        float status_age;
        bool quitting;
        bool selection_changed;

        void buildMenu();
        void buildToolbar();
        void buildLayout();
        tgui::Button::Ptr addToolButton(tgui::Panel::Ptr bar, const string& text, float& x, float width, function<void()> action);

        void handleEvent(const sf::Event& event);
        void handleKey(const sf::Event::KeyPressed& key);
        bool isTyping() const;

        // Things that change the circuit
        void afterEdit(const string& snapshotBefore);
        void afterToggle();
        void afterCircuitReplaced(const string& message);
        void updateSelectionPanel();
        bool renamePart(Component* part, const string& newName);
        bool changeValue(Component* part, int index, double value);

        // Menu and toolbar actions
        void askToKeepChanges(function<void()> thenDo);
        void newCircuit();
        void openCircuit();
        void openPath(const string& path);
        void saveCircuit(function<void()> afterSave = nullptr);
        void saveCircuitAs(function<void()> afterSave = nullptr);
        void undo();
        void redo();
        void toggleRun();
        void stepOnce();
        void resetSimulation();
        void setSpeedFromSlider();
        void showTruthTable();
        void refreshTruthTable();
        void exportTruthTable(const string& csvText);
        void exportWaveforms();
        void showHelp();
        void requestQuit();

        void setStatus(const string& message, bool isError);
        void updateTitle();
        void updateLabels();

    public:
        LogicFlowApp(const string& givenAssetFolder, const string& givenExampleFolder);
        LogicFlowApp(const LogicFlowApp& otherApp) = delete;
        LogicFlowApp& operator=(const LogicFlowApp& otherApp) = delete;
        ~LogicFlowApp();
        bool isReady() const;
        int run(const string& startFile);
};

#endif
