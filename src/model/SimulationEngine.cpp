// Author: Rushan Ali (Member C)
#include "SimulationEngine.h"
#include "Circuit.h"
#include "Constants.h"
#include <cmath>

using namespace std;

SimulationEngine* SimulationEngine::instance = nullptr;

SimulationEngine::SimulationEngine() : SimulationEngine(Constants::DEFAULT_TIME_STEP, 1.0)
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

    base_time = current_time;
    steps_since_base = 0;
    time_step = givenTimeStep;
    return true;
}

double SimulationEngine::getTimeStep() const
{
    return time_step;
}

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

int SimulationEngine::advance(double realSeconds)
{
    if (!running || circuit == nullptr || realSeconds <= 0.0)
    {
        return 0;
    }

    double simulatedTime = realSeconds * speed + leftover_time;
    long stepCount = (long)floor(simulatedTime / time_step);

    leftover_time = simulatedTime - stepCount * time_step;

    if (stepCount > Constants::MAX_STEPS_PER_ADVANCE)
    {
        stepCount = Constants::MAX_STEPS_PER_ADVANCE;
        leftover_time = 0.0;
    }

    for (long i = 0; i < stepCount; i++)
    {
        stepOnce();
    }

    return (int)stepCount;
}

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
