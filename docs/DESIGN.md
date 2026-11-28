# LogicFlow design

The code is in two layers. `src/model` is the simulator and knows nothing about windows; `src/gui` draws it and
turns mouse actions into calls on the model. Nothing in the model includes SFML or TGUI, so the model is tested
on its own (`tests/model_tests.cpp`) and the GUI could be replaced without touching it.

## Class diagram (source for the draw.io version)

The rubric asks for draw.io; this Mermaid source lists every class and relationship to redraw from.

```mermaid
classDiagram
    direction LR
    class Component {
        <<abstract>>
        #id
        #name
        #pins
        #pos_x, pos_y
        #static nextID
        #static live_count
        +evaluate(time, dt)*
        +describe()*
        +typeName()*
        +getParameter(i) / setParameter(i, v)
        +resetState()
    }
    class LogicGate {
        <<abstract>>
        +evaluate(time, dt)
        +compute(a, b)*
    }
    Component <|-- LogicGate
    LogicGate <|-- AndGate
    LogicGate <|-- OrGate
    LogicGate <|-- NotGate
    LogicGate <|-- XorGate
    AndGate <|-- NandGate
    OrGate <|-- NorGate
    XorGate <|-- XnorGate
    Component <|-- InputSwitch
    Component <|-- OutputLed
    Component <|-- VoltageSource
    Component <|-- VoltageDivider
    Component <|-- RCFilter
    Component *-- "1..3" Pin : has

    class WireObserver {
        <<interface>>
        +onSignal(time, voltage)*
    }
    WireObserver <|.. Probe
    Wire o-- "0..*" WireObserver : notifies
    Wire --> "2" Component : joins

    class Circuit {
        -components
        -wires
        -probes
        +connect(from, to, pin)
        +step(time, dt)
        +propagate(time)
        +settle()
    }
    Circuit *-- "0..*" Component
    Circuit *-- "0..*" Wire
    Circuit *-- "0..*" Probe

    class SimulationEngine {
        <<singleton>>
        -static instance
        +advance(realSeconds)
        +stepOnce()
        +reset()
    }
    SimulationEngine o-- Circuit : runs
    TruthTableGenerator o-- Circuit : sweeps
    ComponentFactory ..> Component : creates
    CircuitFile ..> ComponentFactory : uses
    CircuitHistory ..> CircuitFile : snapshots
    CircuitDocument *-- Circuit
    CircuitDocument *-- CircuitHistory

    class ComponentView {
        +draw() template method
        +spriteKey()
        +drawDetails()
        +click()
    }
    ComponentView <|-- SwitchView
    ComponentView <|-- LedView
    ComponentView <|-- SourceView
    ComponentView <|-- AnalogView
    ComponentView --> Component : shows
    ViewFactory ..> ComponentView : creates
    CircuitCanvas *-- "0..*" ComponentView
    CircuitCanvas --> Circuit : edits
    LogicFlowApp *-- CircuitDocument
    LogicFlowApp *-- CircuitCanvas
    LogicFlowApp *-- PalettePanel
    LogicFlowApp *-- PropertiesPanel
    LogicFlowApp *-- WaveformPanel
    LogicFlowApp *-- TruthTableWindow
    LogicFlowApp *-- SpriteLibrary
    LogicFlowApp *-- SoundPlayer
```

## OOP checklist

| Requirement | Where |
|-------------|-------|
| Inheritance (4 levels) | `Component` → `LogicGate` → `AndGate` → `NandGate` (also OR→NOR, XOR→XNOR). `NandGate::compute` reuses `AndGate::compute` and inverts it |
| Polymorphism | `Circuit` stores `vector<Component*>` and calls `evaluate`, `describe`, `typeName`, `getParameter` through the base class. Views: `vector` of `ComponentView` with overridden `spriteKey`, `drawDetails`, `click`. Virtual destructors everywhere a class is used through a base pointer |
| Abstract classes / interface | `Component`, `LogicGate` (pure virtuals), `WireObserver` (pure interface) |
| Operator overloading | `Pin`: `==`, `!=`, `<<`. `Component`: `==`, `<<`. `Circuit`: `[]` (part by id). `Wire`, `Probe`, `TruthTableGenerator`: `<<` |
| Function overloading | `Circuit::connect` (pointers or ids), `Circuit::findComponent` (id or name), `ComponentFactory::create` (type word or `PartInfo`), `CircuitHistory::record` (circuit or snapshot text), `Component::getPin` (const and non-const) |
| Composition | `Circuit` owns and deletes its parts, wires and probes; `Component` holds its `Pin`s by value; `CircuitDocument` owns `Circuit` and `CircuitHistory`; `LogicFlowApp` owns its panels |
| Aggregation | `SimulationEngine` and `TruthTableGenerator` use a `Circuit` they do not own |
| Association | `Wire` points at the two parts it joins; `Probe` points at its wire; each view points at its part |
| Static members | `Component::nextID`, `Component::live_count` (with `resetIdCounter`), `SimulationEngine::instance`, the static factories |
| Dynamic memory | Parts, wires and probes are created with `new` and deleted by `Circuit`; checked with AddressSanitizer and LeakSanitizer |
| Rule of 3 | Classes that own memory or register themselves delete copying: `Circuit`, `Component`, `Wire`, `Probe`, `SimulationEngine`, `CircuitCanvas`, `LogicFlowApp` |
| Constructors | Model classes have a default and a parameterized constructor with initializer lists. GUI classes that hold references (to the circuit, the font) can only be built with them, so they have the parameterized one only |
| No global variables | Constants only: `#define` in `Constants.h`, `constexpr` in `UiStyle.h` |
| Exceptions to bad input | The model never crashes on bad input: refused changes return `false` / `nullptr` and `getLastError()` says why; files report the bad line number |

## Design patterns

| Pattern | Where | Why |
|---------|-------|-----|
| Singleton | `SimulationEngine` | One simulation clock for the program; private constructors, deleted copying |
| Factory | `ComponentFactory`, `ViewFactory` | The palette, file loader and tests ask for a part by its type word; the canvas asks for the right view. Adding a part changes only these two classes |
| Observer | `Wire` (subject) → `WireObserver` ← `Probe` | Probes record every value a wire carries without the wire knowing about probes |
| Template Method | `ComponentView::draw` | Common drawing (sprite, pins, name, selection) once; subclasses fill in `spriteKey` and `drawDetails` |
| Memento | `CircuitHistory` | Undo/redo stores snapshots of the circuit as text; the circuit does not know it is being recorded |
| Mediator | `LogicFlowApp` | Panels never talk to each other; they tell the app, which updates the others |

## SOLID

| Principle | How |
|-----------|-----|
| **S** (high cohesion) | One job per class: `Circuit` holds and checks the circuit, `CircuitFile` reads and writes it, `CircuitHistory` does undo, `CircuitDocument` tracks the file and unsaved changes, `SimulationEngine` runs time, each panel draws one area |
| **O** | A new gate is a subclass with one `compute()` plus one line in each factory; nothing else changes. The properties panel edits any part through the parameter interface, without knowing its type |
| **L** | Every `Component` works anywhere a `Component` is expected: stepping, saving, loading, truth tables, views, the properties panel |
| **I** | `WireObserver` has one method; `Component`'s parameter methods have safe defaults, so parts with nothing to edit implement nothing |
| **D** (low coupling) | `Wire` depends on the `WireObserver` interface, not on `Probe`; the model has no GUI dependency; the GUI depends on the model's public interface, and only the two factories name concrete classes |

## Changes since the proposal

1. Gate symbols, switches and LEDs instead of typing ids. Switches are the truth table inputs and LEDs the outputs (replacing "mark as output").
2. NAND, NOR and XNOR gates added, inheriting from AND, OR and XOR.
3. Undo / redo, CSV export of waveforms, live truth-table highlighting, a speed slider and examples added.
4. `Workspace` became `Circuit` plus `CircuitDocument`; `WaveformPlotter` became the GUI `WaveformPanel` (the proposal's ASCII graph is not needed with a real plot).
5. Rule R5 (one wire per output) relaxed: one output may feed several inputs, which adders need; each input still takes one wire.
