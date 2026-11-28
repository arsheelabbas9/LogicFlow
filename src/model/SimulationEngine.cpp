#include "SimulationEngine.h"
#include "Circuit.h"
#include "Constants.h"
#include <cmath>

using namespace std;

SimulationEngine* SimulationEngine::instance = nullptr;

// Both constructors are private, only getInstance() can make the engine
SimulationEngine::SimulationEngine() : SimulationEngine(DEFAULT_TIME_STEP, 1.0)
{
}

SimulationEngine::SimulationEngine(double givenTimeStep, double givenSpeed)
    : circuit(nullptr), time_step(givenTimeStep), current_time(0.0), base_time(0.0), steps_since_base(0), steps_done(0), speed(givenSpeed), leftover_time(0.0), running(true)
{
}

SimulationEngine* SimulationEngine::getInstance()
{
    if (instance == nullptr)
    {
        instance = new SimulationEngine();
    }

    return instance;
}

void SimulationEngine::destroyInstance()
{
    delete instance;
    instance = nullptr;
}

void SimulationEngine::setCircuit(Circuit* givenCircuit)
{
    circuit = givenCircuit;
}

Circuit* SimulationEngine::getCircuit() const
{
    return circuit;
}

bool SimulationEngine::setTimeStep(double givenTimeStep)
{
    if (givenTimeStep <= 0.0 || givenTimeStep > 1.0)
    {
        return false;
    }

    // The clock keeps its time: counting starts again from here with the new step
    base_time = current_time;
    steps_since_base = 0;
    time_step = givenTimeStep;
    return true;
}

double SimulationEngine::getTimeStep() const
{
    return time_step;
}

// Simulated seconds per real second, from a thousand times slower to a hundred times faster
bool SimulationEngine::setSpeed(double givenSpeed)
{
    if (givenSpeed < 0.001 || givenSpeed > 100.0)
    {
        return false;
    }

    speed = givenSpeed;
    return true;
}

double SimulationEngine::getSpeed() const
{
    return speed;
}

double SimulationEngine::getCurrentTime() const
{
    return current_time;
}

long SimulationEngine::getStepsDone() const
{
    return steps_done;
}

void SimulationEngine::start()
{
    running = true;
}

void SimulationEngine::pause()
{
    running = false;
}

void SimulationEngine::togglePause()
{
    running = !running;
}

bool SimulationEngine::isRunning() const
{
    return running;
}

// Runs as many whole time steps as fit in the real time that passed, the remainder carries over
// Gives back the number of steps done; a huge gap is capped so the window never freezes
int SimulationEngine::advance(double realSeconds)
{
    if (!running || circuit == nullptr || realSeconds <= 0.0)
    {
        return 0;
    }

    double simulatedTime = realSeconds * speed + leftover_time;
    long stepCount = (long)floor(simulatedTime / time_step);

    leftover_time = simulatedTime - stepCount * time_step;

    if (stepCount > MAX_STEPS_PER_ADVANCE)
    {
        stepCount = MAX_STEPS_PER_ADVANCE;
        leftover_time = 0.0;
    }

    for (long i = 0; i < stepCount; i++)
    {
        stepOnce();
    }

    return (int)stepCount;
}

// The time is built from the step count so rounding errors do not pile up
void SimulationEngine::stepOnce()
{
    if (circuit == nullptr)
    {
        return;
    }

    circuit->step(current_time, time_step);
    steps_done++;
    steps_since_base++;
    current_time = base_time + steps_since_base * time_step;
}

// Back to time 0 with every pin at 0 V, then the circuit is passed through once so
// switches and DC sources show their values straight away
void SimulationEngine::reset()
{
    current_time = 0.0;
    base_time = 0.0;
    steps_since_base = 0;
    steps_done = 0;
    leftover_time = 0.0;

    if (circuit != nullptr)
    {
        circuit->resetState();
        circuit->propagate(0.0);
    }
}
