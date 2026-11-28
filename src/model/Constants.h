#ifndef CONSTANTS_H
#define CONSTANTS_H

// Global constants only, the project has no global variables

// Voltages: a pin above the threshold reads as logic 1
#define HIGH_VOLTAGE 5.0
#define LOW_VOLTAGE 0.0
#define THRESHOLD_VOLTAGE 2.5

// Pins
#define PIN_INPUT 0
#define PIN_OUTPUT 1
#define MAX_PINS 3

// Size limits of one circuit
#define MAX_COMPONENTS 200
#define MAX_WIRES 400
#define MAX_PROBES 6
#define MAX_NAME_LENGTH 16

// Truth tables: switches are the inputs, LEDs are the outputs
#define MAX_TRUTH_INPUTS 6
#define MAX_TRUTH_OUTPUTS 10
#define MAX_TRUTH_ROWS 64
#define MAX_TRUTH_COLUMNS 16

// Simulation
#define DEFAULT_TIME_STEP 0.0005
#define SETTLE_TIME_STEP 1000.0
#define MAX_STEPS_PER_ADVANCE 20000
#define MAX_PROBE_SAMPLES 4000

// Waveform types of a voltage source
#define WAVE_DC 0
#define WAVE_SQUARE 1
#define WAVE_SINE 2
#define PI_VALUE 3.14159265358979323846

// Saved files and undo
#define FILE_HEADER "LOGICFLOW"
#define FILE_VERSION 2
#define HISTORY_LIMIT 60

#endif
