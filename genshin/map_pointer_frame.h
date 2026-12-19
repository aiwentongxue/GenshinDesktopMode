#pragma once
#include <cmath>
#include <cstdint>

// Captured on the AppKit thread. Both NSEvent.locationInWindow and the
// content rectangle use window points with their origin at the lower left.
// Using that same source for every packet avoids sampling another display's
// global cursor between a queued mouse-down and mouse-up.
class DesktopMapPointerFrame {
    double left=0,bottom=0,width=0,height=0;
    uint64_t revision=0;
    bool active=false;
public:
    bool ready() const { return active; }
    void cancel() { active=false; }
    bool capture(double x,double y,double w,double h,uint64_t focus) {
        left=x;bottom=y;width=w;height=h;revision=focus;
        active=std::isfinite(x)&&std::isfinite(y)&&std::isfinite(w)&&std::isfinite(h)&&w>0&&h>0;
        return active;
    }
    bool position(double x,double y,uint64_t focus,float &u,float &v) const {
        if(!active || revision!=focus || !std::isfinite(x) || !std::isfinite(y)) return false;
        u=(x-left)/width;
        v=(y-bottom)/height;
        return std::isfinite(u)&&std::isfinite(v);
    }
};
