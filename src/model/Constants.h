#ifndef CONSTANTS_H
#define CONSTANTS_H

// Author: Arsheel Abbas (Member A)
class Constants
{
    public:
        static constexpr double HIGH_VOLTAGE = 5.0;
        static constexpr double LOW_VOLTAGE = 0.0;
        static constexpr double THRESHOLD_VOLTAGE = 2.5;
        static constexpr int PIN_INPUT = 0;
        static constexpr int PIN_OUTPUT = 1;
        static constexpr int MAX_PINS = 3;
        static constexpr int MAX_COMPONENTS = 200;
        static constexpr int MAX_WIRES = 400;
        static constexpr int MAX_PROBES = 6;
        static constexpr int MAX_NAME_LENGTH = 16;
        static constexpr int MAX_TRUTH_INPUTS = 6;
        static constexpr int MAX_TRUTH_OUTPUTS = 10;
        static constexpr int MAX_TRUTH_ROWS = 64;
        static constexpr int MAX_TRUTH_COLUMNS = 16;
        static constexpr double DEFAULT_TIME_STEP = 0.0005;
        static constexpr double SETTLE_TIME_STEP = 1000.0;
        static constexpr int MAX_STEPS_PER_ADVANCE = 20000;
        static constexpr int MAX_PROBE_SAMPLES = 4000;
        static constexpr int WAVE_DC = 0;
        static constexpr int WAVE_SQUARE = 1;
        static constexpr int WAVE_SINE = 2;
        static constexpr double PI_VALUE = 3.14159265358979323846;
        static constexpr const char* FILE_HEADER = "LOGICFLOW";
        static constexpr int FILE_VERSION = 2;
        static constexpr int HISTORY_LIMIT = 60;
        static bool isHighVoltage(double voltage);
};

#endif
