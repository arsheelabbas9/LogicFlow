# LogicFlow design

The code is in two layers. `src/model` is the simulator and knows nothing about windows; `src/gui` draws it and
turns mouse actions into calls on the model. Nothing in the model includes SFML or TGUI, so the model is tested
on its own (`tests/model_tests.cpp`) and the GUI could be replaced without touching it.

## Class diagram

`LogicFlow_UML.drawio` (open at https://app.diagrams.net, File > Open) shows all 46 classes with their real
attributes and methods, generated from the headers. The diagram is black and white, and every line is labelled with its relationship.
Arrows: hollow triangle = inheritance, dashed hollow triangle = realisation, filled diamond = composition,
hollow diamond = aggregation, open arrow = association, dashed open arrow = dependency.

## OOP checklist

| Requirement | Where |
|-------------|-------|
| Inheritance (4 levels) | `Component` → `LogicGate` → `AndGate` → `NandGate` (also OR→NOR, XOR→XNOR). `NandGate::compute` reuses `AndGate::compute` and inverts it |
| Polymorphism | `Circuit` stores `vector<Component*>` and calls `evaluate`, `clone`, `describe`, `typeName`, `getParameter` through the base class. Views: `vector` of `ComponentView` with overridden `spriteKey`, `drawDetails`, `click`. Virtual destructors everywhere a class is used through a base pointer |
| Abstract classes / interface | `Component`, `LogicGate` (pure virtuals), `WireObserver` (pure interface) |
| Operator overloading | `Pin`: `==`, `!=`, `<`, `>`, `<<`. `Component`: `==`, `<<`. `Circuit`: `[]` (part by id). `Wire`, `Probe`, `TruthTableGenerator`: `<<` |
| Function overloading | `Circuit::connect` (pointers or ids), `Circuit::findComponent` (id or name), `ComponentFactory::create` (type word or `PartInfo`), `CircuitHistory::record` (circuit or snapshot text), `Component::getPin` (const and non-const) |
| Composition | `Circuit` owns and deletes its parts, wires and probes; `Component` holds its `Pin`s by value; `CircuitDocument` owns `Circuit` and `CircuitHistory`; `LogicFlowApp` owns its panels |
| Aggregation | `SimulationEngine` and `TruthTableGenerator` use a `Circuit` they do not own |
| Association | `Wire` points at the two parts it joins; `Probe` points at its wire; each view points at its part |
| Static members | `Component::nextID`, `Component::live_count` (with `resetIdCounter`), `SimulationEngine::instance`, the static factories |
| Dynamic memory | Parts, wires and probes are created with `new` and deleted by `Circuit`; checked with AddressSanitizer and LeakSanitizer |
| Rule of 3 | `Circuit` has a destructor, a deep-copy constructor and a deep-copy `operator=` (self-assignment checked): parts are cloned with `clone()`, wires and probes rebuilt by name. Used by File > Duplicate circuit and by the truth table. `Component` has a protected copy constructor for `clone()`. `Wire`, `Probe`, `SimulationEngine`, `CircuitCanvas` and `LogicFlowApp` delete copying |
| Constructors | Model classes have a default and a parameterized constructor with initializer lists. GUI classes that hold references (to the circuit, the font) can only be built with them, so they have the parameterized one only |
| No global variables | Constants are `static constexpr` members of the classes `Constants` and `UiStyle` |
| Exceptions to bad input | The model never crashes on bad input: refused changes return `false` / `nullptr` and `getLastError()` says why; files report the bad line number |

## Design patterns

| Pattern | Where | Why |
|---------|-------|-----|
| Singleton | `SimulationEngine` | One simulation clock for the program; private constructors, deleted copying |
| Factory | `ComponentFactory`, `ViewFactory` | The palette, file loader and tests ask for a part by its type word; the canvas asks for the right view. Adding a part changes only these two classes |
| Observer | `Wire` (subject) → `WireObserver` ← `Probe` | Probes record every value a wire carries without the wire knowing about probes |
| Template Method | `ComponentView::draw` | Common drawing (sprite, pins, name, selection) once; subclasses fill in `spriteKey` and `drawDetails` |
| Prototype | `Component::clone()` | Ctrl+D and circuit copying duplicate a part without knowing its concrete type |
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
4. Ctrl+D (duplicate a part) and File > Duplicate circuit implement proposal row 15.
5. `Workspace` became `Circuit` plus `CircuitDocument`; `WaveformPlotter` became the GUI `WaveformPanel` (the proposal's ASCII graph is not needed with a real plot).
6. Rule R5 (one wire per output) relaxed: one output may feed several inputs, which adders need; each input still takes one wire.
