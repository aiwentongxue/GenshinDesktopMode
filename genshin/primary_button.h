#pragma once
#include <array>
#include <cstddef>

// AppKit can deliver both halves of a trackpad tap between two Unity updates.
// Present each transition for one input frame, preserving its event position.
class DesktopPrimaryButton {
public:
    struct Point { float x=0, y=0; bool valid=false; };
    struct Frame {
        bool down=false;
        Point position{};
        bool map=false, moved=false, explicitEdge=false;
    };

    void cancel() {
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

    Frame frame(bool physicalDown=false) {
        // Only a real AppKit down can begin a press. A snapshot can end a
        // missing release, including a short tap never visible to the poller.
        if(received && physicalDown) {
            sawPhysicalHold=true;
            missingUpFrames=0;
        } else if(received && delivered && ++missingUpFrames >= (sawPhysicalHold ? 2u : (capture.map ? 16u : 4u))) {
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
    Frame capture{};
    Point origin{};
    int width=0,height=0;
    std::array<Frame,8> queue{};
    std::size_t first=0,count=0;
    bool received=false,delivered=false,neutral=false;
    bool sawPhysicalHold=false;
    unsigned missingUpFrames=0;
};
