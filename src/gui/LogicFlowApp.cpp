#include "LogicFlowApp.h"
#include "CircuitCanvas.h"
#include "PalettePanel.h"
#include "PropertiesPanel.h"
#include "WaveformPanel.h"
#include "TruthTableWindow.h"
#include "ValueText.h"
#include "Circuit.h"
#include "CircuitFile.h"
#include "Component.h"
#include "InputSwitch.h"
#include "Probe.h"
#include "Wire.h"
#include "SimulationEngine.h"
#include "TruthTableGenerator.h"
#include "ComponentFactory.h"
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <vector>

using namespace std;

// Layout sizes in pixels
static const float MENU_HEIGHT = 24.0f;
static const float TOOLBAR_HEIGHT = 44.0f;
static const float STATUS_HEIGHT = 26.0f;
static const float PALETTE_WIDTH = 200.0f;
static const float PROPERTIES_WIDTH = 270.0f;
static const float WAVEFORM_HEIGHT = 210.0f;
static const float DEFAULT_SPEED_SLIDER = 60.0f;

// TGUI layouts accept expressions like "100% - 460"; this turns a std::string into one
static tgui::Layout layout(const string& expression)
{
    return tgui::Layout(tgui::String(expression));
}

LogicFlowApp::LogicFlowApp(const string& givenAssetFolder, const string& givenExampleFolder)
    : asset_folder(givenAssetFolder), example_folder(givenExampleFolder),
      window(sf::VideoMode({1440, 900}), "LogicFlow", sf::Style::Default), gui(window),
      sprites(givenAssetFolder + "/sprites"), sounds(givenAssetFolder + "/sounds"), document("Untitled"),
      engine(SimulationEngine::getInstance()), status_age(0.0f), quitting(false), selection_changed(true)
{
    window.setFramerateLimit(60);

    if (!font.openFromFile(asset_folder + "/fonts/DejaVuSans.ttf") || sprites.getCount() == 0)
    {
        return;
    }

    tgui::Theme::setDefault(asset_folder + "/theme/Black.txt");
    gui.setFont(tgui::Font(asset_folder + "/fonts/DejaVuSans.ttf"));

    engine->setCircuit(&document.getCircuit());
    engine->start();

    canvas = make_unique<CircuitCanvas>(document.getCircuit(), sprites, sounds, font);
    palette = make_unique<PalettePanel>(sprites);
    properties = make_unique<PropertiesPanel>();
    waveform = make_unique<WaveformPanel>(font);
    truth_window = make_unique<TruthTableWindow>();

    canvas->setOnEdit([this](const string& snapshotBefore) { afterEdit(snapshotBefore); });
    canvas->setOnToggle([this]() { afterToggle(); });
    canvas->setOnSelection([this]() { selection_changed = true; });
    canvas->setOnStatus([this](const string& message, bool isError) { setStatus(message, isError); });
    palette->setOnPick([this](const PartInfo& info) { canvas->beginPlacement(info); });
    properties->setHandlers([this](Component* part, const string& name) { return renamePart(part, name); },
                            [this](Component* part, int index, double value) { return changeValue(part, index, value); },
                            [this]() { canvas->deleteSelection(); }, [this]() { canvas->addProbeToSelectedWire(); },
                            [this]() { showTruthTable(); });
    waveform->setHandlers([this]() { exportWaveforms(); },
                          [this]() {
                              for (int p = 0; p < document.getCircuit().getProbeCount(); p++)
                              {
                                  document.getCircuit().getProbeAt(p)->clear();
                              }
                          });
    truth_window->setOnExport([this](const string& csvText) { exportTruthTable(csvText); });

    buildLayout();
    buildToolbar();
    buildMenu();
    setSpeedFromSlider();
    engine->reset();
    updateTitle();
    setStatus("Welcome to LogicFlow. Drag a part from the left, or open an example from the File menu.", false);
}

LogicFlowApp::~LogicFlowApp()
{
    engine->setCircuit(nullptr);
    SimulationEngine::destroyInstance();
}

bool LogicFlowApp::isReady() const
{
    return canvas != nullptr;
}

// ---------------- building the window ----------------

void LogicFlowApp::buildLayout()
{
    string paletteRight = to_string((int)PALETTE_WIDTH);
    string sides = to_string((int)(PALETTE_WIDTH + PROPERTIES_WIDTH));
    string topSpace = to_string((int)(MENU_HEIGHT + TOOLBAR_HEIGHT));

    tgui::ScrollablePanel::Ptr paletteWidget = palette->getWidget();
    paletteWidget->setPosition({0, MENU_HEIGHT + TOOLBAR_HEIGHT});
    paletteWidget->setSize({PALETTE_WIDTH, layout("100% - " + topSpace + " - " + to_string((int)STATUS_HEIGHT))});
    gui.add(paletteWidget);

    tgui::CanvasSFML::Ptr canvasWidget = canvas->getWidget();
    canvasWidget->setPosition({PALETTE_WIDTH, MENU_HEIGHT + TOOLBAR_HEIGHT});
    canvasWidget->setSize({layout("100% - " + sides), layout("100% - " + topSpace + " - " + to_string((int)(STATUS_HEIGHT + WAVEFORM_HEIGHT)))});
    gui.add(canvasWidget);

    tgui::Panel::Ptr waveformWidget = waveform->getWidget();
    waveformWidget->setPosition({PALETTE_WIDTH, layout("100% - " + to_string((int)(STATUS_HEIGHT + WAVEFORM_HEIGHT)))});
    waveformWidget->setSize({layout("100% - " + sides), WAVEFORM_HEIGHT});
    gui.add(waveformWidget);

    tgui::Panel::Ptr propertiesWidget = properties->getWidget();
    propertiesWidget->setPosition({layout("100% - " + to_string((int)PROPERTIES_WIDTH)), MENU_HEIGHT + TOOLBAR_HEIGHT});
    propertiesWidget->setSize({PROPERTIES_WIDTH, layout("100% - " + topSpace + " - " + to_string((int)STATUS_HEIGHT))});
    gui.add(propertiesWidget);

    tgui::Panel::Ptr statusBar = tgui::Panel::create({"100%", STATUS_HEIGHT});
    statusBar->setPosition({0, layout("100% - " + to_string((int)STATUS_HEIGHT))});
    statusBar->getRenderer()->setBackgroundColor(tgui::Color(18, 20, 26));
    status_label = tgui::Label::create("");
    status_label->setPosition({10, 4});
    status_label->setTextSize(13);
    statusBar->add(status_label);
    count_label = tgui::Label::create("");
    count_label->setPosition({"100% - 330", 4});
    count_label->setTextSize(13);
    count_label->getRenderer()->setTextColor(tgui::Color(150, 160, 175));
    statusBar->add(count_label);
    gui.add(statusBar);

    tgui::ChildWindow::Ptr tableWidget = truth_window->getWidget();
    tableWidget->setPosition({"(&.width - width) / 2", 120});
    gui.add(tableWidget);
}

tgui::Button::Ptr LogicFlowApp::addToolButton(tgui::Panel::Ptr bar, const string& text, float& x, float width, function<void()> action)
{
    tgui::Button::Ptr button = tgui::Button::create(text);

    button->setPosition({x, 8});
    button->setSize({width, 28});
    button->onPress([action]() { action(); });
    bar->add(button);
    x += width + 6.0f;
    return button;
}

void LogicFlowApp::buildToolbar()
{
    tgui::Panel::Ptr bar = tgui::Panel::create({"100%", TOOLBAR_HEIGHT});
    bar->setPosition({0, MENU_HEIGHT});
    bar->getRenderer()->setBackgroundColor(tgui::Color(38, 42, 52));
    float x = 8.0f;

    addToolButton(bar, "New", x, 56, [this]() { newCircuit(); });
    addToolButton(bar, "Open", x, 60, [this]() { openCircuit(); });
    addToolButton(bar, "Save", x, 60, [this]() { saveCircuit(); });
    x += 14.0f;
    addToolButton(bar, "Undo", x, 60, [this]() { undo(); });
    addToolButton(bar, "Redo", x, 60, [this]() { redo(); });
    addToolButton(bar, "Delete", x, 66, [this]() { canvas->deleteSelection(); });
    x += 14.0f;
    run_button = addToolButton(bar, "Pause", x, 70, [this]() { toggleRun(); });
    addToolButton(bar, "Step", x, 56, [this]() { stepOnce(); });
    addToolButton(bar, "Reset", x, 60, [this]() { resetSimulation(); });
    x += 10.0f;

    tgui::Label::Ptr speedTitle = tgui::Label::create("Speed");
    speedTitle->setPosition({x, 12});
    speedTitle->setTextSize(13);
    bar->add(speedTitle);
    x += 48.0f;

    speed_slider = tgui::Slider::create(0, 100);
    speed_slider->setStep(1);
    speed_slider->setValue(DEFAULT_SPEED_SLIDER);
    speed_slider->setPosition({x, 15});
    speed_slider->setSize({130, 14});
    speed_slider->onValueChange([this]() { setSpeedFromSlider(); });
    bar->add(speed_slider);
    x += 140.0f;

    speed_label = tgui::Label::create("x1");
    speed_label->setPosition({x, 12});
    speed_label->setTextSize(13);
    bar->add(speed_label);
    x += 66.0f;

    probe_button = tgui::ToggleButton::create("Probe tool");
    probe_button->setPosition({x, 8});
    probe_button->setSize({92, 28});
    probe_button->onToggle([this](bool down) { canvas->setProbeTool(down); });
    bar->add(probe_button);
    x += 98.0f;

    addToolButton(bar, "Truth table", x, 96, [this]() { showTruthTable(); });
    addToolButton(bar, "Fit view", x, 74, [this]() { canvas->resetView(); });

    sound_button = tgui::ToggleButton::create("Sound");
    sound_button->setPosition({x, 8});
    sound_button->setSize({64, 28});
    sound_button->setDown(true);
    sound_button->onToggle([this](bool down) { sounds.setMuted(!down); });
    bar->add(sound_button);

    x += 76.0f;
    time_label = tgui::Label::create("");
    time_label->setPosition({x, 12});
    time_label->setTextSize(13);
    time_label->getRenderer()->setTextColor(tgui::Color(120, 200, 255));
    bar->add(time_label);

    gui.add(bar);
}

void LogicFlowApp::buildMenu()
{
    menu = tgui::MenuBar::create();
    menu->setSize({"100%", MENU_HEIGHT});

    menu->addMenu("File");
    menu->addMenuItem("New");
    menu->addMenuItem("Open...");
    menu->addMenuItem("Save");
    menu->addMenuItem("Save as...");
    menu->addMenuItem("Export truth table (CSV)...");
    menu->addMenuItem("Export waveforms (CSV)...");
    menu->addMenuItem("Quit");

    vector<string> examples;
    error_code problem;

    for (const auto& entry : filesystem::directory_iterator(example_folder, problem))
    {
        if (entry.path().extension() == ".lfc" || entry.path().extension() == ".txt")
        {
            examples.push_back(entry.path().filename().string());
        }
    }

    sort(examples.begin(), examples.end());

    for (const string& example : examples)
    {
        menu->addMenuItem({"File", "Open example", example});
        menu->connectMenuItem({"File", "Open example", example}, [this, example]() {
            askToKeepChanges([this, example]() { openPath(example_folder + "/" + example); });
        });
    }

    menu->addMenu("Edit");
    menu->addMenuItem("Undo");
    menu->addMenuItem("Redo");
    menu->addMenuItem("Delete selected");
    menu->addMenuItem("Add probe to selected wire");

    menu->addMenu("Simulation");
    menu->addMenuItem("Run / Pause");
    menu->addMenuItem("Step");
    menu->addMenuItem("Reset");
    menu->addMenuItem("Truth table");

    menu->addMenu("View");
    menu->addMenuItem("Fit circuit");
    menu->addMenuItem("Zoom in");
    menu->addMenuItem("Zoom out");

    menu->addMenu("Help");
    menu->addMenuItem("How to use LogicFlow");

    menu->connectMenuItem("File", "New", [this]() { newCircuit(); });
    menu->connectMenuItem("File", "Open...", [this]() { openCircuit(); });
    menu->connectMenuItem("File", "Save", [this]() { saveCircuit(); });
    menu->connectMenuItem("File", "Save as...", [this]() { saveCircuitAs(); });
    menu->connectMenuItem("File", "Export truth table (CSV)...", [this]() { showTruthTable(); });
    menu->connectMenuItem("File", "Export waveforms (CSV)...", [this]() { exportWaveforms(); });
    menu->connectMenuItem("File", "Quit", [this]() { requestQuit(); });
    menu->connectMenuItem("Edit", "Undo", [this]() { undo(); });
    menu->connectMenuItem("Edit", "Redo", [this]() { redo(); });
    menu->connectMenuItem("Edit", "Delete selected", [this]() { canvas->deleteSelection(); });
    menu->connectMenuItem("Edit", "Add probe to selected wire", [this]() { canvas->addProbeToSelectedWire(); });
    menu->connectMenuItem("Simulation", "Run / Pause", [this]() { toggleRun(); });
    menu->connectMenuItem("Simulation", "Step", [this]() { stepOnce(); });
    menu->connectMenuItem("Simulation", "Reset", [this]() { resetSimulation(); });
    menu->connectMenuItem("Simulation", "Truth table", [this]() { showTruthTable(); });
    menu->connectMenuItem("View", "Fit circuit", [this]() { canvas->resetView(); });
    menu->connectMenuItem("View", "Zoom in", [this]() { canvas->zoomBy(1.2f); });
    menu->connectMenuItem("View", "Zoom out", [this]() { canvas->zoomBy(1.0f / 1.2f); });
    menu->connectMenuItem("Help", "How to use LogicFlow", [this]() { showHelp(); });

    gui.add(menu);
}

// ---------------- events ----------------

bool LogicFlowApp::isTyping() const
{
    tgui::Widget::Ptr focused = gui.getFocusedLeaf();

    return focused != nullptr && focused->getWidgetType() == "EditBox";
}

void LogicFlowApp::handleEvent(const sf::Event& event)
{
    if (event.is<sf::Event::Closed>())
    {
        requestQuit();
        return;
    }

    sf::Vector2i mousePosition = sf::Mouse::getPosition(window);

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        mousePosition = moved->position;
    }
    else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
    {
        mousePosition = pressed->position;
    }
    else if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>())
    {
        mousePosition = released->position;
    }
    else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        mousePosition = wheel->position;
    }

    // Decided before TGUI sees the event: a press on the palette starts placing during handleEvent
    bool overCanvas = gui.getWidgetAtPos({(float)mousePosition.x, (float)mousePosition.y}, true) == canvas->getWidget();
    bool isMouse = event.is<sf::Event::MouseMoved>() || event.is<sf::Event::MouseButtonPressed>() ||
                   event.is<sf::Event::MouseButtonReleased>() || event.is<sf::Event::MouseWheelScrolled>();

    gui.handleEvent(event);

    if (isMouse && (overCanvas || canvas->isBusy()))
    {
        canvas->handleEvent(event, overCanvas);
    }

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (!isTyping())
        {
            handleKey(*key);
        }
    }
}

// Ctrl on Windows and Linux, Cmd on macOS
void LogicFlowApp::handleKey(const sf::Event::KeyPressed& key)
{
    bool command = key.control || key.system;

    if (command)
    {
        switch (key.code)
        {
            case sf::Keyboard::Key::N: newCircuit(); break;
            case sf::Keyboard::Key::O: openCircuit(); break;
            case sf::Keyboard::Key::S: key.shift ? saveCircuitAs() : saveCircuit(); break;
            case sf::Keyboard::Key::Z: key.shift ? redo() : undo(); break;
            case sf::Keyboard::Key::Y: redo(); break;
            case sf::Keyboard::Key::T: showTruthTable(); break;
            case sf::Keyboard::Key::Q: requestQuit(); break;
            default: break;
        }

        return;
    }

    switch (key.code)
    {
        case sf::Keyboard::Key::Space: toggleRun(); break;
        case sf::Keyboard::Key::Delete:
        case sf::Keyboard::Key::Backspace: canvas->deleteSelection(); break;
        case sf::Keyboard::Key::Escape:
            canvas->cancelAction();
            canvas->clearSelection();
            probe_button->setDown(false);
            break;
        case sf::Keyboard::Key::P: canvas->addProbeToSelectedWire(); break;
        case sf::Keyboard::Key::F: canvas->resetView(); break;
        case sf::Keyboard::Key::R: resetSimulation(); break;
        case sf::Keyboard::Key::Period: stepOnce(); break;
        case sf::Keyboard::Key::Equal:
        case sf::Keyboard::Key::Add: canvas->zoomBy(1.2f); break;
        case sf::Keyboard::Key::Hyphen:
        case sf::Keyboard::Key::Subtract: canvas->zoomBy(1.0f / 1.2f); break;
        default: break;
    }
}

// ---------------- changes to the circuit ----------------

// Every undoable change ends here: remember it, pass it through the circuit, update the window
void LogicFlowApp::afterEdit(const string& snapshotBefore)
{
    document.commit(snapshotBefore);
    document.getCircuit().propagate(engine->getCurrentTime());
    updateTitle();
    refreshTruthTable();
}

// Flipping a switch is saved with the file but is not worth an undo step
void LogicFlowApp::afterToggle()
{
    document.markDirty();
    document.getCircuit().propagate(engine->getCurrentTime());
    updateTitle();
}

// After undo, redo, open and new every part is a new object, so the views are rebuilt
void LogicFlowApp::afterCircuitReplaced(const string& message)
{
    canvas->rebuildViews();
    engine->reset();
    selection_changed = true;
    updateTitle();
    refreshTruthTable();
    setStatus(message, false);
}

void LogicFlowApp::updateSelectionPanel()
{
    if (canvas->getSelectedPart() != nullptr)
    {
        properties->showPart(canvas->getSelectedPart());
    }
    else if (canvas->getSelectedWire() != nullptr)
    {
        properties->showWire(canvas->getSelectedWire());
    }
    else if (canvas->getSelectedProbe() != nullptr)
    {
        properties->showProbe(canvas->getSelectedProbe());
    }
    else
    {
        properties->showCircuit(document.getCircuit());
    }
}

bool LogicFlowApp::renamePart(Component* part, const string& newName)
{
    string before = CircuitFile::toText(document.getCircuit());

    if (!document.getCircuit().renameComponent(part, newName))
    {
        setStatus(document.getCircuit().getLastError(), true);
        sounds.play("error");
        return false;
    }

    afterEdit(before);
    selection_changed = true;
    setStatus("Renamed to " + newName + ".", false);
    return true;
}

bool LogicFlowApp::changeValue(Component* part, int index, double value)
{
    string before = CircuitFile::toText(document.getCircuit());

    if (!part->setParameter(index, value))
    {
        setStatus("That value is not allowed for " + part->getParameterName(index) + ".", true);
        sounds.play("error");
        return false;
    }

    afterEdit(before);
    setStatus(part->getName() + ": " + part->getParameterName(index) + " = " + formatValue(value, ""), false);
    return true;
}

// ---------------- files ----------------

// Asks "save first?" when there are unsaved changes, then does the action unless the user cancels
void LogicFlowApp::askToKeepChanges(function<void()> thenDo)
{
    if (!document.isDirty())
    {
        thenDo();
        return;
    }

    tgui::MessageBox::Ptr box = tgui::MessageBox::create("Unsaved changes", "Save the changes to " + document.getCircuit().getName() + " first?", {"Save", "Don't save", "Cancel"});

    box->setPosition({"(&.width - width) / 2", "(&.height - height) / 2"});
    box->onButtonPress([this, box, thenDo](const tgui::String& button) {
        gui.remove(box);

        if (button == "Save")
        {
            saveCircuit(thenDo);
        }
        else if (button == "Don't save")
        {
            thenDo();
        }
    });
    gui.add(box);
}

void LogicFlowApp::newCircuit()
{
    askToKeepChanges([this]() {
        document.newCircuit("Untitled");
        afterCircuitReplaced("New circuit. Drag parts from the palette to start.");
        canvas->resetView();
    });
}

void LogicFlowApp::openCircuit()
{
    askToKeepChanges([this]() {
        tgui::FileDialog::Ptr dialog = tgui::FileDialog::create("Open circuit", "Open");

        dialog->setPath(document.hasFilePath() ? filesystem::path(document.getFilePath()).parent_path().string() : example_folder);
        dialog->setFileTypeFilters({{"LogicFlow circuits (*.lfc, *.txt)", {"*.lfc", "*.txt"}}, {"All files", {}}});
        dialog->setPosition({"(&.width - width) / 2", "(&.height - height) / 2"});
        dialog->onFileSelect([this](const vector<tgui::Filesystem::Path>& paths) {
            if (!paths.empty())
            {
                openPath(paths[0].asString().toStdString());
            }
        });
        gui.add(dialog);
    });
}

void LogicFlowApp::openPath(const string& path)
{
    if (!document.open(path))
    {
        setStatus("Could not open " + filesystem::path(path).filename().string() + ": " + document.getLastError(), true);
        sounds.play("error");
        return;
    }

    afterCircuitReplaced("Opened " + filesystem::path(path).filename().string() + ".");
    canvas->resetView();
    sounds.play("click");
}

void LogicFlowApp::saveCircuit(function<void()> afterSave)
{
    if (!document.hasFilePath())
    {
        saveCircuitAs(afterSave);
        return;
    }

    if (!document.save())
    {
        setStatus(document.getLastError(), true);
        sounds.play("error");
        return;
    }

    sounds.play("save");
    setStatus("Saved " + document.getFilePath() + ".", false);
    updateTitle();

    if (afterSave)
    {
        afterSave();
    }
}

// The circuit takes the file's name if it has none yet
void LogicFlowApp::saveCircuitAs(function<void()> afterSave)
{
    tgui::FileDialog::Ptr dialog = tgui::FileDialog::create("Save circuit as", "Save");
    string suggested = document.getCircuit().getName() == "Untitled" ? "my_circuit.lfc" : document.getCircuit().getName() + ".lfc";

    dialog->setFileMustExist(false);
    dialog->setPath(document.hasFilePath() ? filesystem::path(document.getFilePath()).parent_path().string() : filesystem::current_path().string());
    dialog->setFilename(suggested);
    dialog->setFileTypeFilters({{"LogicFlow circuits (*.lfc)", {"*.lfc"}}});
    dialog->setPosition({"(&.width - width) / 2", "(&.height - height) / 2"});
    dialog->onFileSelect([this, afterSave](const vector<tgui::Filesystem::Path>& paths) {
        if (paths.empty())
        {
            return;
        }

        filesystem::path path(paths[0].asString().toStdString());

        if (path.extension() != ".lfc" && path.extension() != ".txt")
        {
            path += ".lfc";
        }

        if (document.getCircuit().getName() == "Untitled")
        {
            string name = path.stem().string();

            for (char& letter : name)
            {
                if (!isalnum((unsigned char)letter))
                {
                    letter = '_';
                }
            }

            name = name.substr(0, 16);

            if (Circuit::isValidName(name))
            {
                document.getCircuit().setName(name);
            }
        }

        if (!document.saveAs(path.string()))
        {
            setStatus(document.getLastError(), true);
            sounds.play("error");
            return;
        }

        sounds.play("save");
        setStatus("Saved " + path.string() + ".", false);
        updateTitle();

        if (afterSave)
        {
            afterSave();
        }
    });
    gui.add(dialog);
}

void LogicFlowApp::undo()
{
    if (!document.undo())
    {
        setStatus("Nothing to undo.", false);
        return;
    }

    canvas->rebuildViews();
    document.getCircuit().propagate(engine->getCurrentTime());
    selection_changed = true;
    sounds.play("undo");
    updateTitle();
    refreshTruthTable();
    setStatus("Undone.", false);
}

void LogicFlowApp::redo()
{
    if (!document.redo())
    {
        setStatus("Nothing to redo.", false);
        return;
    }

    canvas->rebuildViews();
    document.getCircuit().propagate(engine->getCurrentTime());
    selection_changed = true;
    sounds.play("undo");
    updateTitle();
    refreshTruthTable();
    setStatus("Redone.", false);
}

// ---------------- simulation ----------------

void LogicFlowApp::toggleRun()
{
    engine->togglePause();
    run_button->setText(engine->isRunning() ? "Pause" : "Run");
    setStatus(engine->isRunning() ? "Running." : "Paused. Switches still work; Step moves one time step.", false);
}

void LogicFlowApp::stepOnce()
{
    if (engine->isRunning())
    {
        toggleRun();
    }

    engine->stepOnce();
    setStatus("Stepped to t = " + formatTime(engine->getCurrentTime()) + ".", false);
}

void LogicFlowApp::resetSimulation()
{
    engine->reset();
    setStatus("Simulation reset to t = 0.", false);
}

// The slider is logarithmic: 0 is a thousand times slower than real time, 100 is a hundred times faster
// Slow speeds also get a finer time step, so a fast RC curve is drawn smoothly
void LogicFlowApp::setSpeedFromSlider()
{
    double speed = pow(10.0, -3.0 + 5.0 * speed_slider->getValue() / 100.0);

    engine->setSpeed(speed);
    engine->setTimeStep(max(0.000001, min(DEFAULT_TIME_STEP, speed / 2000.0)));
    speed_label->setText("x" + formatValue(speed, ""));
}

// The table is made from a scratch copy, so the live simulation (capacitor charge, time) is not touched
void LogicFlowApp::showTruthTable()
{
    Circuit scratch;
    CircuitFile copier;

    if (!copier.fromText(CircuitFile::toText(document.getCircuit()), scratch))
    {
        setStatus(copier.getLastError(), true);
        return;
    }

    TruthTableGenerator generator(&scratch);

    if (!generator.generate())
    {
        setStatus(generator.getLastError(), true);
        sounds.play("error");
        return;
    }

    truth_window->fill(generator, document.getCircuit().getName(), document.getCircuit().hasAnalogParts());
    sounds.play("click");
    setStatus("Truth table of " + to_string(generator.getInputCount()) + " inputs and " + to_string(generator.getOutputCount()) + " outputs.", false);
}

// Keeps an open table up to date while the circuit is being edited
void LogicFlowApp::refreshTruthTable()
{
    if (!truth_window->isOpen())
    {
        return;
    }

    Circuit scratch;
    CircuitFile copier;

    if (!copier.fromText(CircuitFile::toText(document.getCircuit()), scratch))
    {
        return;
    }

    TruthTableGenerator generator(&scratch);

    if (generator.generate())
    {
        truth_window->fill(generator, document.getCircuit().getName(), document.getCircuit().hasAnalogParts());
    }
}

void LogicFlowApp::exportTruthTable(const string& csvText)
{
    tgui::FileDialog::Ptr dialog = tgui::FileDialog::create("Export truth table", "Save");

    dialog->setFileMustExist(false);
    dialog->setFilename(document.getCircuit().getName() + "_truth_table.csv");
    dialog->setPosition({"(&.width - width) / 2", "(&.height - height) / 2"});
    dialog->onFileSelect([this, csvText](const vector<tgui::Filesystem::Path>& paths) {
        if (paths.empty())
        {
            return;
        }

        ofstream outFile(paths[0].asString().toStdString());

        if (!outFile.is_open())
        {
            setStatus("Could not write that file.", true);
            return;
        }

        outFile << csvText;
        sounds.play("save");
        setStatus("Truth table saved to " + paths[0].asString().toStdString() + ".", false);
    });
    gui.add(dialog);
}

// One row per sample: probe, time, voltage, so probes added at different times still line up
void LogicFlowApp::exportWaveforms()
{
    if (document.getCircuit().getProbeCount() == 0)
    {
        setStatus("There are no probes to export. Click a wire and press P first.", true);
        sounds.play("error");
        return;
    }

    tgui::FileDialog::Ptr dialog = tgui::FileDialog::create("Export waveforms", "Save");

    dialog->setFileMustExist(false);
    dialog->setFilename(document.getCircuit().getName() + "_waveforms.csv");
    dialog->setPosition({"(&.width - width) / 2", "(&.height - height) / 2"});
    dialog->onFileSelect([this](const vector<tgui::Filesystem::Path>& paths) {
        if (paths.empty())
        {
            return;
        }

        ofstream outFile(paths[0].asString().toStdString());

        if (!outFile.is_open())
        {
            setStatus("Could not write that file.", true);
            return;
        }

        outFile << "probe,time_s,voltage_V\n";

        for (int p = 0; p < document.getCircuit().getProbeCount(); p++)
        {
            const Probe* probe = document.getCircuit().getProbeAt(p);

            for (int i = 0; i < probe->getSampleCount(); i++)
            {
                outFile << probe->getName() << "," << probe->getTime(i) << "," << probe->getVoltage(i) << "\n";
            }
        }

        sounds.play("save");
        setStatus("Waveforms saved to " + paths[0].asString().toStdString() + ".", false);
    });
    gui.add(dialog);
}

void LogicFlowApp::showHelp()
{
    tgui::ChildWindow::Ptr help = tgui::ChildWindow::create("How to use LogicFlow");
    tgui::Label::Ptr text = tgui::Label::create(
        "Building\n"
        "  Drag a part from the palette onto the canvas (or click it, then click the canvas).\n"
        "  Drag from an output pin to an input pin to draw a wire (either direction works).\n"
        "  Drag a connected input pin to move that wire end; drop it on empty space to delete it.\n"
        "  Drag a part to move it. Click a switch to flip it between 0 and 1.\n"
        "  Select a part to rename it and edit its values on the right (4.7k, 10u, 2m ...).\n\n"
        "Watching\n"
        "  Wires glow green and show moving dots when they carry a 1.\n"
        "  Click a wire and press P (or turn on the Probe tool) to plot it in the waveform panel.\n"
        "  Truth table (Ctrl+T) lists every switch combination and every LED.\n"
        "  The speed slider slows time down to watch fast RC curves, or speeds it up.\n\n"
        "Keys (Cmd instead of Ctrl on a Mac)\n"
        "  Ctrl+N new   Ctrl+O open   Ctrl+S save   Ctrl+Shift+S save as\n"
        "  Ctrl+Z undo  Ctrl+Y or Ctrl+Shift+Z redo   Del delete   Esc cancel\n"
        "  Space run / pause   .  step   R reset   P probe   F fit view   + / - zoom\n"
        "  Right-drag or drag empty space to move the view, mouse wheel to zoom.\n\n"
        "Credits: see CREDITS.md (schem symbols CC BY 4.0, Kenney sounds and UI CC0,\n"
        "DejaVu fonts, TGUI theme). Made with SFML and TGUI.");

    text->setPosition({14, 12});
    text->setTextSize(13);
    help->add(text);
    help->setClientSize({text->getSize().x + 28.0f, text->getSize().y + 24.0f});
    help->setPosition({"(&.width - width) / 2", "(&.height - height) / 2"});
    gui.add(help);
}

void LogicFlowApp::requestQuit()
{
    askToKeepChanges([this]() {
        quitting = true;
        window.close();
    });
}

// ---------------- status ----------------

void LogicFlowApp::setStatus(const string& message, bool isError)
{
    if (status_label == nullptr)
    {
        return;
    }

    status_label->setText(message);
    status_label->getRenderer()->setTextColor(isError ? tgui::Color(255, 110, 110) : tgui::Color(210, 216, 225));
    status_age = 0.0f;
}

void LogicFlowApp::updateTitle()
{
    window.setTitle("LogicFlow - " + document.getTitle());
}

void LogicFlowApp::updateLabels()
{
    const Circuit& circuit = document.getCircuit();

    time_label->setText("t = " + formatTime(engine->getCurrentTime()) + (engine->isRunning() ? "   running" : "   paused"));
    count_label->setText(to_string(circuit.getComponentCount()) + " parts   " + to_string(circuit.getWireCount()) + " wires   " +
                         to_string(circuit.getProbeCount()) + " probes");
}

// ---------------- main loop ----------------

int LogicFlowApp::run(const string& startFile)
{
    if (!isReady())
    {
        return 1;
    }

    if (!startFile.empty())
    {
        openPath(startFile);
    }

    sf::Clock clock;

    while (window.isOpen())
    {
        float realSeconds = min(0.1f, clock.restart().asSeconds());

        while (const optional<sf::Event> event = window.pollEvent())
        {
            handleEvent(*event);
        }

        if (quitting)
        {
            break;
        }

        if (selection_changed)
        {
            selection_changed = false;
            updateSelectionPanel();
        }

        Circuit& circuit = document.getCircuit();

        circuit.setProbeInterval(waveform->getWindowSeconds() / 1500.0);
        engine->advance(realSeconds);
        canvas->update(realSeconds);
        properties->refresh(circuit);

        if (truth_window->isOpen())
        {
            vector<InputSwitch*> inputs = circuit.getInputs();
            int row = 0;

            for (size_t i = 0; i < inputs.size(); i++)
            {
                row = row * 2 + (inputs[i]->getState() ? 1 : 0);
            }

            truth_window->highlightRow(row);
        }

        updateLabels();
        canvas->render();
        waveform->render(circuit, engine->getCurrentTime());
        window.clear(sf::Color(18, 20, 26));
        gui.draw();
        window.display();
    }

    return 0;
}
