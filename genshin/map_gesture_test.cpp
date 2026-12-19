#include "map_gesture.h"
#include "map_pointer_frame.h"
#include "map_flick.h"
#include <cassert>
#include <limits>
#include <cstdio>

int main() {
    DesktopMapPointerFrame viewport;
    float x,y;
    assert(viewport.capture(21,25,1920,1080,1));
    assert(viewport.position(981,835,1,x,y)&&x==.5f&&y==.75f);
    assert(!viewport.position(981,835,2,x,y));
    viewport.cancel();
    assert(!viewport.position(981,835,1,x,y));
    assert(!viewport.capture(0,0,NAN,1080,1));
    DesktopPrimaryButton button;
    using Point=DesktopPrimaryButton::Point;
    Point start{.5f,.5f,true}, finish{.75f,.625f,true};
    DesktopMapGesture gesture;
    using Surface=DesktopMapGesture::Surface;
    auto run=[&](bool hardware,bool mayBegin=true,bool inside=true,bool icon=false) {
        const auto f=button.frame(hardware);
        return gesture.update(f.down,inside,!mayBegin?Surface::blocked:icon?Surface::marker:Surface::background,0,f.position.x*2560,f.position.y*1440,
                              !f.down && f.explicitEdge && f.map,f.moved);
    };
    // Two complete trackpad clicks between input frames stay separate.
    for (auto p:{start,finish}) {button.event(true,true,p,true,2560,1440);button.event(false,true,p);}
    for(int i=0;i<2;++i) {
        assert(!run(false).click);
        assert(run(false).click);
    }
    assert(!run(false).click);
    button.event(true,true,start,true,2560,1440);
    button.event(false,true,finish);
    assert(!run(false).click);
    auto fast=run(false);
    assert(fast.began && fast.ended && fast.x==640 && fast.y==180 && !fast.click);
    button.event(true,true,start,true,2560,1440);
    button.motion(finish);button.motion(start);
    button.event(false,true,start);
    assert(!run(false).click && !run(false).click);
    for(int reason=0;reason<4;++reason) {
        button.event(true,true,start,true,2560,1440);
        assert(!run(true,reason!=0).click);
        if(reason==1) {button.cancel();run(false);}
        if(reason==2) {assert(!run(false).click);assert(!run(false).click);}
        button.event(false,true,start);
        assert(!run(false,true,reason!=3).click);
    }
    button.event(true,true,start,true,2560,1440);
    assert(!run(true,true,true,true).began);
    button.event(false,true,start);
    auto iconTap=run(false);
    assert(!iconTap.click && !iconTap.cancelMarkerClick);
    button.event(true,true,start,true,2560,1440);
    run(true,true,true,true);
    button.motion(finish);
    auto pan=run(true);
    assert(pan.began && pan.cancelMarkerClick && !pan.click);
    assert(!run(true).cancelMarkerClick);
    button.event(false,true,finish);
    assert(run(false).ended);

    // A polled device can publish many packets in a single render frame.
    // Only the newest absolute position is delivered. Check reversals, a
    // mid-drag pause, no replay, and exact release distance at different refresh rates.
    for(int hz:{125,1000,8000})for(int fps:{30,60,120}) {
        button.event(true,true,start,true,2560,1440);
        run(true);
        int n=0;
        float position=0;
        for(int frame=1;frame<=fps;++frame) {
            while(n<(frame*hz)/fps){
                ++n;
                const float u=std::min(n/float(hz),.5f);
                button.motion({.5f+u*.25f,.5f,true});
            }
            auto step=run(true);
            position+=step.x;
            assert(step.x>=0 && !step.click && !step.ended);
            if(frame>fps/2+1)assert(step.x==0);
        }
        assert(std::fabs(position-320)<.01f);
        button.event(false,true,start);
        auto release=run(false);
        assert(release.x==-320 && release.ended && !release.click);
    }
    for(int rate:{30,60,120,240}) {
        button.event(true,true,start,true,2560,1440);
        assert(!run(true).began);
        float sum=0;
        for(int i=1;i<rate;++i) {
            button.motion({.5f+.25f*i/rate,.5f,true});
            auto step=run(true);assert(!step.click && !step.ended && step.x>=0);
            sum+=step.x;
        }
        button.event(false,true,finish);
        auto end=run(false);assert(end.ended&&!end.click);
        assert(fabs(sum+end.x-640)<.01f);
    }
    puts("Map: edge positions, UI, cancellation, quick swipe, coalescing and 30–240 Hz movement passed");
}
