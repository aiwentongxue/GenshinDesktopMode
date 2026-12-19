#include "primary_button.h"
#include <cassert>

int main() {
    DesktopPrimaryButton button;
    const DesktopPrimaryButton::Point press{.25f,.75f,true};
    const DesktopPrimaryButton::Point release{.35f,.65f,true};
    for(unsigned i=0;i<1200;++i) assert(!button.frame(i%2==0).down);

    for(unsigned i=0;i<2;++i) {
        button.event(true,true,press);
        button.event(true,true,press); // the window can receive the event again
        button.event(false,true,release);
    }
    for(unsigned i=0;i<2;++i) {
        auto down=button.frame(), up=button.frame();
        assert(down.down && down.position.x==press.x);
        assert(!up.down && up.position.y==release.y);
    }
    assert(!button.frame().down);

    button.event(true,false,press);
    assert(!button.frame(true).down);

    button.event(true,true,press);
    for(unsigned i=0;i<1200;++i) assert(button.frame(true).down);
    assert(button.frame(false).down);
    assert(!button.frame(false).down);
    for(unsigned i=0;i<1200;++i) assert(!button.frame(i%2==0).down);

    // A short tap can be missed by both the release callback and the poller.
    button.event(true,true,press);
    for(unsigned i=0;i<4;++i) assert(button.frame(false).down);
    assert(!button.frame(false).down);
    button.event(false,true,release);
    assert(!button.frame(false).down);

    button.event(true,true,press);
    assert(button.frame(true).down);
    button.cancel(); // the game lost focus or changed input owner
    for(unsigned i=0;i<1200;++i) assert(!button.frame(true).down);
    button.event(false,true,release);
    button.event(true,true,press);
    button.event(false,true,release);
    assert(button.frame().down && !button.frame().down);

    // Foreign right-button state can last for an entire drag in a different
    // window. Only a local down starts a sprint and the two releases are independent.
    DesktopPrimaryButton secondary;
    secondary.event(true,false,{});
    for(unsigned i=0;i<240;++i) assert(!secondary.frame(true).down);
    button.event(true,true,press,true,2560,1440);
    secondary.event(true,true,{});
    secondary.event(false,false,{});
    button.event(false,true,release);
    assert(secondary.frame(false).down && button.frame(true).down);
    assert(!secondary.frame(false).down && button.frame().explicitEdge);
    secondary.event(true,true,{});
    for(unsigned i=0;i<90;++i) assert(secondary.frame(true).down);
    secondary.cancel();
    for(unsigned i=0;i<16;++i) assert(!secondary.frame(true).down);

    for(unsigned i=0;i<5;++i) {
        button.event(true,true,press);
        button.event(false,true,release);
    }
    for(unsigned i=0;i<16;++i) assert(!button.frame().down);
}
