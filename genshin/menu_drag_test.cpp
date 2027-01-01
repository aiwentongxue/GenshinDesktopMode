#include "primary_button.h"
#include <cassert>
#include <cstdio>

using Mouse=DesktopPrimaryButton;
struct Menu {
    Mouse button;
    bool edge(bool down,double t,double x=100) {
        return button.primaryEvent(down,true,{float(x/1000),.5f,true},false,2000,1000,{x,50,t});
    }
    void drag() {
        edge(true,1);
        assert(button.frame(true,1).down);
        button.menuMotion(130,50);
        edge(false,2); // Moved away and back between game frames.
        auto up=button.frame(false,2);
        assert(!up.down && up.explicitEdge && up.moved && !up.map);
    }
};

int main() {
    // Extra press gap and duration in ms at the four observed character
    // switches, and during achievement list scrolling.
    struct Pair { int gap, duration; };
    for(auto p:{Pair{54,10},Pair{47,16},Pair{53,13},Pair{20,10},Pair{20,8}}) {
        for(int fps:{30,60,120,240}) {
            Menu m;m.drag();
            const double start=2+p.gap*.001,end=start+p.duration*.001;
            m.edge(true,start);
            for(double t=start;t<end;t+=1./fps)assert(!m.button.frame(true,t).down);
            assert(m.edge(false,end));
            auto idle=m.button.frame(false,end);
            assert(!idle.down&&!idle.explicitEdge);
            m.edge(true,2.12);m.edge(false,2.13);
            assert(m.button.frame().down);
            auto real=m.button.frame();
            assert(!real.down && real.explicitEdge && !real.moved);
        }
    }
    // Normal double tap and a release within click slop retain all edges.
    Menu clicks;
    for(int i=0;i<2;++i) {
        clicks.edge(true,1+i*.035);
        clicks.edge(false,1.01+i*.035,103);
        assert(clicks.button.frame().down);
        auto up=clicks.button.frame();assert(!up.down && !up.moved && up.explicitEdge);
    }
    // A repeat can still move with the pointer. Crossing the drag
    // threshold alone cannot prove that the new down is intentional.
    Menu moving;moving.drag();
    moving.edge(true,2.02);
    moving.button.menuMotion(111,50);
    assert(!moving.button.frame(true,2.024).down);
    assert(moving.edge(false,2.028,111));
    assert(!moving.button.frame().explicitEdge);
    // More than one short pair can follow a drag release.
    moving.edge(true,2.044);
    assert(moving.edge(false,2.060));
    assert(!moving.button.frame().explicitEdge);

    // The system mask can release before AppKit delivers the up.
    for(bool late:{false,true}) {
        Menu early;
        early.edge(true,1);assert(early.button.frame(true,1.01).down);
        early.button.menuMotion(140,50);
        assert(early.button.frame(false,1.02).down);
        auto end=early.button.frame(false,1.03);
        assert(!end.down && end.moved && !end.explicitEdge);
        if(late)early.edge(false,1.04,140);
        early.edge(true,1.07,140);
        assert(early.edge(false,1.082,140));
        assert(!early.button.frame().down);
    }

    // A second deliberate drag keeps its original press position.
    Menu next;next.drag();
    next.edge(true,2.02);
    next.button.menuMotion(111,50);
    auto second=next.button.frame(true,2.068);
    assert(second.down && second.position.x==.1f);
    next.edge(false,2.09,154);
    assert(next.button.frame(false,2.09).moved);
    Menu hold;hold.drag();
    hold.edge(true,2.02);
    assert(hold.button.frame(true,2.07).down);
    hold.edge(false,2.18);
    assert(hold.button.frame().explicitEdge);
    Menu queued;queued.drag();
    queued.edge(true,2.04);queued.edge(false,2.1);
    assert(queued.button.frame().down && queued.button.frame().explicitEdge);
    // A focus change or missing release must not replay a pending click.
    Menu cancel;cancel.drag();cancel.edge(true,2.02);cancel.button.cancel();
    assert(!cancel.button.frame(true,2.1).down);
    assert(!cancel.button.frame(false,2.2).explicitEdge);
    Menu missing;missing.drag();missing.edge(true,2.02);
    assert(!missing.button.frame(false,2.1).down);
    assert(!missing.button.frame(true,2.2).down);
    // Neither map presses nor gameplay after returning from a menu wait.
    for(bool map:{true,false}) {
        Menu m;m.drag();
        m.button.primaryEvent(true,true,{.5f,.5f,map},map,1000,500,{});
        assert(m.button.frame(true,2.01).down);
        m.button.primaryEvent(false,true,{.5f,.5f,map},map,1000,500,{});
        assert(!m.button.frame(false,2.02).down);
    }
    puts("Menu drag: post-release repeats, taps, consecutive drags, cancellation, map and gameplay passed");
}
