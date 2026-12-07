#ifndef SIMULATIONENGINE_H
#define SIMULATIONENGINE_H

using namespace std;

class Circuit;

// Author: Rushan Ali (Member C)
class SimulationEngine
{
    private:
        static SimulationEngine* instance;
        Circuit* circuit;
        double time_step;
        double current_time;
        double base_time;
        long steps_since_base;
        long steps_done;
        double speed;
        double leftover_time;
        bool running;
        SimulationEngine();
        SimulationEngine(double givenTimeStep, double givenSpeed);

    public:
        SimulationEngine(const SimulationEngine& otherEngine) = delete;
        SimulationEngine& operator=(const SimulationEngine& otherEngine) = delete;
        static SimulationEngine* getInstance();
        static void destroyInstance();

        void setCircuit(Circuit* givenCircuit);
        Circuit* getCircuit() const;
        bool setTimeStep(double givenTimeStep);
        double getTimeStep() const;
        bool setSpeed(double givenSpeed);
        double getSpeed() const;
        double getCurrentTime() const;
        long getStepsDone() const;

        void start();
        void pause();
        void togglePause();
        bool isRunning() const;

        int advance(double realSeconds);
        void stepOnce();
        void reset();
};

#endif
