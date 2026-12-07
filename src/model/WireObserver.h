#ifndef WIREOBSERVER_H
#define WIREOBSERVER_H

// Author: Rushan Ali (Member C)
class WireObserver
{
    public:
        WireObserver();
        virtual ~WireObserver();
        virtual void onSignal(double currentTime, double voltage) = 0;
};

#endif
