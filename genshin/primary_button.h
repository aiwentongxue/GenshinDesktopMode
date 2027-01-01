#pragma once
#include <array>
#include <cstddef>

// AppKit can deliver both halves of a trackpad tap between two Unity updates.
// Present each transition for one input frame, preserving its event position.
class DesktopPrimaryButton {
public:
    struct Point { float x=0, y=0; bool valid=false; };
    // AppKit window points and event time, independent of render scale and FPS.
    // A zero timestamp opts out (captured gameplay, map and native gestures).
    struct MenuPoint { double x=0,y=0,time=0; };
    struct Frame {
        bool down=false;
        Point position{};
        bool map=false, moved=false, explicitEdge=false;
    };

    void cancel() {
        menuStart={};lastDragEnd=0;deferred=menuMoved=false;
        first=count=0;
        capture={};
        received=delivered=false;
        sawPhysicalHold=false;missingUpFrames=0;
        neutral=true;
    }

    // Remember excursions even if a drag returns to its origin between
    // two game updates. Never turn a missed mouse-up into a pin.
    void motion(Point point) {
        if (!received || !capture.map || !point.valid) return;
        capture.position=point;
        const float dx=(point.x-origin.x)*width, dy=(point.y-origin.y)*height;
        capture.moved |= dx*dx+dy*dy>=dragThreshold*dragThreshold;
        missingUpFrames=0;
    }

    static constexpr float dragThreshold=10;
    void event(bool down, bool eligible, Point point, bool map=false, int w=0, int h=0) {
        if (down==received || (down && !eligible)) return;
        if (count==queue.size()) {
            // A stalled client must not replay a burst of old attacks.
            cancel();
            return;
        }
        if (down) {
            width=w;height=h;origin=point;
            capture={true,point,map && point.valid && w>0 && h>0,false,true};
        } else {
            motion(point);
            capture.down=false;
            capture.position=point;
            capture.explicitEdge=point.valid;
        }
        received=down;
        sawPhysicalHold=false;missingUpFrames=0;
        queue[(first+count)%queue.size()]=capture;
        ++count;
    }

    // A brief second press can arrive while the pointer is still moving
    // after a menu drag. Only defer close follow-ups. Motion alone does
    // not disambiguate a repeat from the start of a second drag.
    void menuMotion(double x,double y) {
        if(!menuStart.time || menuMoved)return;
        const double dx=x-menuStart.x,dy=y-menuStart.y;
        menuMoved=dx*dx+dy*dy>=menuThreshold*menuThreshold;
    }
    // True if a short repeat was consumed without posting either edge.
    bool primaryEvent(bool down,bool eligible,Point point,bool map,int w,int h,MenuPoint sample) {
        if(down) {
            if(received || deferred || !eligible)return false;
            const double gap=sample.time-lastDragEnd;
            const bool menu=!map && point.valid && sample.time>0;
            menuStart=menu?sample:MenuPoint{};
            menuMoved=false;
            if(menu && lastDragEnd>0 && gap>=0 && gap<=repeatGap) {
                deferred=true;
                deferredPoint=point;
                return false;
            }
            lastDragEnd=0;
        } else if(menuStart.time) {
            if(sample.time>0)menuMotion(sample.x,sample.y);
            const double age=sample.time-menuStart.time;
            if(deferred && (sample.time<=0 || (age>=0 && age<=repeatDuration))) {
                deferred=menuMoved=false;
                menuStart={};
                return true;
            }
            deliverDeferred();
            finishMenu(sample.time);
        }
        event(down,eligible,point,map,w,h);
        return false;
    }

    Frame frame(bool physicalDown=false,double now=0) {
        if(deferred && now-menuStart.time>repeatDuration) {
            if(physicalDown)deliverDeferred();
            else {deferred=menuMoved=false;menuStart={};}
        }
        // Only a real AppKit down can begin a press. A snapshot can end a
        // missing release, including a short tap never visible to the poller.
        if(received && physicalDown) {
            sawPhysicalHold=true;
            missingUpFrames=0;
        } else if(received && delivered && ++missingUpFrames >= (sawPhysicalHold ? 2u : (capture.map ? 16u : 4u))) {
            // A delayed, or entirely missing, mouse-up must still close
            // a drag and protect its release, never manufacture a click.
            finishMenu(now);
            event(false,true,{});
        }
        if (neutral) { neutral=false; return {}; }
        if (!count) {
            if (delivered && capture.map) return {true,capture.position,true,capture.moved,false};
            return {delivered,{}};
        }
        Frame edge=queue[first];
        first=(first+1)%queue.size();
        --count;
        delivered=edge.down;
        return edge;
    }

private:
    static constexpr double menuThreshold=5;
    static constexpr double repeatGap=.100,repeatDuration=.040;
    MenuPoint menuStart{};
    Point deferredPoint{};
    double lastDragEnd=0;
    bool deferred=false,menuMoved=false;
    void finishMenu(double time) {
        if(menuStart.time && menuMoved && received) {
            capture.moved=true;
            lastDragEnd=time;
        }
        menuStart={};menuMoved=false;
    }
    void deliverDeferred() {
        if(!deferred)return;
        deferred=false;lastDragEnd=0;
        event(true,true,deferredPoint);
    }
    Frame capture{};
    Point origin{};
    int width=0,height=0;
    std::array<Frame,8> queue{};
    std::size_t first=0,count=0;
    bool received=false,delivered=false,neutral=false;
    bool sawPhysicalHold=false;
    unsigned missingUpFrames=0;
};
