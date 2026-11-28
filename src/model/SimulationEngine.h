#ifndef SIMULATIONENGINE_H
#define SIMULATIONENGINE_H

using namespace std;

class Circuit;

// Singleton: the program has exactly one simulation clock
// Aggregation: it runs a Circuit that it does not own
// The window calls advance() every frame with the real time that passed; speed turns real
// seconds into simulated seconds, so a 1 ms RC curve can be watched slowly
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
