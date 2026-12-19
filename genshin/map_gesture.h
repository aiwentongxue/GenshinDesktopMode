#pragma once
#include "mouse_drag_state.h"
#include "primary_button.h"

// Only a complete click on the same exposed map surface is a pin request.
// A drag may start AND end in one update, including on a busy 30 Hz frame.
struct DesktopMapGesture : DesktopMouseDragState {
    enum class Surface { blocked, background, marker };
    struct Step : Sample { bool click=false, cancelMarkerClick=false; };
    Surface start=Surface::blocked;
    Step update(bool down,bool available,Surface target,uint64_t focus,float x,float y,
                bool explicitRelease,bool movedBetweenFrames) {
        if(down && !held) start=target;
        const bool ending=held && !down && armed && available && focus==revision &&
            std::isfinite(x) && std::isfinite(y) && explicitRelease;
        Step out;
        if (ending) {
            // Sample the final position while the gesture still owns the
            // pointer. This retains its last delta and the drag threshold.
            static_cast<Sample &>(out)=sample(true,true,false,focus,x,y,DesktopPrimaryButton::dragThreshold);
            out.click=start==Surface::background && !dragging && !movedBetweenFrames;
            out.ended=dragging;
            sample(false,false,false,focus,x,y);
        } else {
            static_cast<Sample &>(out)=sample(down,available,target!=Surface::blocked,focus,x,y,DesktopPrimaryButton::dragThreshold);
        }
        // An icon owns an ordinary click. Once the camera follows the cursor
        // the button must not also trigger, even if it stays under the cursor.
        out.cancelMarkerClick=out.began && start==Surface::marker;
        return out;
    }
};
