#include "primary_button.h"
#include "primary_release.h"
#include <cassert>
#include <cstdio>

using namespace DesktopPrimaryRelease;

static void checkBits() {
    static_assert(word==10 && bit==8);
    // The other buttons share these words. Neither their levels nor their
    // transitions may change when the two Mouse0 edge flags conflict.
    for(unsigned bits=0;bits<16;++bits) {
        const bool previous=bits&1;
        const uint32_t held=(bits&2?bit:0)|0x10;
        const uint32_t originalDown=(bits&4?bit:0)|0x80000051;
        const uint32_t originalUp=(bits&8?bit:0)|0x102;
        uint32_t down=originalDown,up=originalUp;
        bool conflict=!(bits&2) && (bits&12)==12;
        assert(reconcile(previous,held,down,up)==conflict);
        assert(down==(conflict ? 0x80000051u : originalDown));
        assert(up==(conflict && !previous ? 0x102u : originalUp));
        assert(!reconcile(previous,held,down,up));
    }
}

static void aim(unsigned frames) {
    DesktopPrimaryButton left,right;
    constexpr uint32_t secondary=bit<<1;
    uint32_t held=0;
    bool previous=false;
    unsigned presses=0,releases=0;
    auto sample=[&](bool physicalLeft,bool replay,bool expectedLeft) {
        uint32_t down=0,up=0;
        auto set=[&](uint32_t mask,bool value) {
            if (value && !(held&mask)) down|=mask;
            if (!value && (held&mask)) up|=mask;
            if (value) held|=mask; else held&=~mask;
        };
        // A second source reasserts Mouse0 before the desktop input update.
        if(replay) set(bit,true);
        bool primaryDown=left.frame(physicalLeft).down;
        bool aiming=right.frame(true).down;
        set(bit,primaryDown);
        set(secondary,aiming);
        if(replay && !primaryDown) assert((down&up&bit) && !(held&bit));
        if(aiming && !primaryDown) reconcile(previous,held,down,up);
        assert((held&secondary) && !(up&secondary));
        assert(bool((held|down)&bit)==expectedLeft);
        assert(bool(down&bit)==(expectedLeft && !previous));
        assert(bool(up&bit)==(!expectedLeft && previous));
        presses+=(down&bit)!=0;
        releases+=(up&bit)!=0;
        previous=primaryDown;
    };
    right.event(true,true,{});
    sample(false,false,false);
    left.event(true,true,{});
    left.event(false,true,{}); // a complete tap between updates
    sample(false,false,true);
    sample(false,false,false);
    for(unsigned i=0;i<frames;++i) sample(false,true,false);
    // A real second press must work immediately, even during an echo.
    left.event(true,true,{});
    sample(true,true,true);
    for(unsigned i=0;i<frames;++i) sample(true,false,true);
    left.event(false,true,{});
    sample(false,false,false);
    for(unsigned i=0;i<frames;++i) sample(false,true,false);
    assert(presses==2 && releases==2);
    right.event(false,true,{});
    assert(!right.frame(false).down && !left.frame(false).down);
}
int main() {
    checkBits();
    for(unsigned frames:{1,3,8,60,120,240,1200}) aim(frames);
    puts("Aimed tap, repeat press, sustained fire, independent release and conflicting Unity edges passed");
}
