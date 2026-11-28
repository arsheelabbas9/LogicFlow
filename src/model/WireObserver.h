#ifndef WIREOBSERVER_H
#define WIREOBSERVER_H

// Observer pattern: anything that wants to hear every value a wire carries implements this
// The Wire only knows this small interface, not the Probe class (dependency inversion)
class WireObserver
{
    public:
        virtual ~WireObserver() = default;
        virtual void onSignal(double currentTime, double voltage) = 0;
};

#endif
