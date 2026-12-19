#include "map_motion.h"
#include "map_flick.h"
#include <cassert>
#include <cstdio>

static void resample(int hz, int fps) {
    DesktopMapClock clock;
    DesktopMapMotion path;
    double rawError=0, filteredError=0, last=0, lastRaw=0;
    const double step=1./fps;
    int event=0;
    for (int i=0; i<=fps*2; ++i) {
        // Ordered display frames with variable main-thread delivery times.
        const double now=10+i*step+((i%5==2)?step*.28:0.);
        const double phase=clock.tick(now);
        while ((event+1.)/hz<=now-10.) {
            ++event;
            path.push(float(event)/hz, -float(event)/hz, 10.+double(event)/hz);
        }
        float x=float(event)/hz, y=-x;
        const float raw=x;
        path.position(phase,clock.period(),x,y);
        assert(x>=last && x<=raw && y==-x);
        if (i>16) {
            rawError+=std::abs(raw-lastRaw-step);
            filteredError+=std::abs(x-last-step);
        }
        lastRaw=raw;
        last=x;
    }
    // When reports are sparser than frames, never extrapolate positions.
    if (hz<fps) assert(filteredError<=rawError);
    else assert(filteredError<rawError);
    // Stop completely, even if no mouse-up has been received.
    float x=float(event)/hz, y=-x;
    path.position(clock.tick(12+step),clock.period(),x,y);
    assert(x==float(event)/hz && y==-x);
}

int main() {
    for (int fps:{30,60,120,240}) {
        for (int hz:{125,1000,8000}) resample(hz,fps);
        DesktopMapClock clock;
        const double step=1./fps;
        for (int i=0; i<40; ++i) clock.tick(3+i*step);
        DesktopMapFlick flick;
        flick.begin(clock.tick(3+40*step));
        const double released=clock.tick(3+41*step);
        flick.dragFrame(1500*step,0,1000,released);
        assert(flick.release(released));
        double previous=1500*step, distance=0;
        for (int i=42; flick.active(); ++i) {
            const double late=(i%7==4)?.55*step:0.;
            const double now=clock.tick(3+i*step+late);
            const auto delta=flick.advance(1000,now);
            assert(delta.x>0 && delta.x<previous*1.04);
            previous=delta.x;
            distance+=delta.x;
            assert(i<200);
        }
        assert(std::abs(distance-1500*.115*(1-std::exp(-.42/.115)))<.001);
        // Long pauses remain visible to the flick cancellation policy.
        assert(clock.tick(10)==10 && clock.period()==0);
        assert(clock.tick(NAN)==0 && clock.period()==0);
    }
    DesktopMapMotion path;
    path.push(0,0,1);
    path.push(1,1,1.01);
    float x=1,y=1;
    path.position(1.011,.016,x,y);
    assert(x>.49 && x<.51 && x==y);
    x=y=1;
    path.position(1.027,.016,x,y);
    assert(x==1 && y==1);
    path.reset();
    path.push(0,0,2);
    path.push(1,1,2); // Coalesced reports.
    path.position(2,.016,x,y);
    assert(x==1 && y==1);
    path.push(0,0,NAN);
    path.push(1,1,3);
    path.position(3,.016,x,y);
    assert(x==1 && y==1);
    path.push(0,0,3.01);
    path.position(3.01,.016,x,y); // A queued click belongs to another press.
    assert(x==1 && y==1);
    puts("map pacing, interpolation, stop and frame-rate changes passed");
}
