#import <Foundation/Foundation.h>
#include <atomic>
#include <cassert>
#include <cstring>
#include "../genshin/primary_button.h"
#include "../genshin/pointer_touch.h"
#include "../genshin/screen_metrics.h"

// Fixture for the managed scene queries used by the actual press classifier.
static bool modern = true;
static bool IsModernRuntime() { return modern; }
namespace NativeBridge { static DesktopScreenMetrics screenMetrics; }
namespace DesktopControlPreference { static std::atomic<bool> gameplayReady{true}; }
namespace TeleportCursorBridge {
    static int type, page;
    static struct { void *header[3]; uint64_t count; void *first; } pages{{}, 1, &page};
    static bool resolved = true, active = true, found = true;
    static bool Resolve() { return resolved; }
    static void *TypeObject(const char *assembly, const char *ns, const char *name) {
        assert(!strcmp(assembly, "Assembly-CSharp.dll") && !strcmp(ns, "MoleMole"));
        assert(!strcmp(name, "MonoFindFaultInLevelPage"));
        return &type;
    }
    static void *Find(void *t) { assert(t == &type); return found ? &pages : nullptr; }
    static bool Active(void *p) { return p == &page && active; }
}
namespace NativeCameraPointer {
    struct Vector2 { float x, y; };
    static Vector2 last;
    static bool ok = true;
    static void *ui = nullptr;
    static int casts = 0;
    static bool RaycastUI(Vector2 point, void *&hit) {
        ++casts;
        last = point;
        hit = ui;
        return ok;
    }
}
#include "../genshin/native_find_fault.h"

int main() {
    using namespace TeleportCursorBridge;
    using namespace NativeCameraPointer;
    using NativeFindFault::BeginsSceneTap;
    const DesktopPrimaryButton::Point left{.25f, .375f, true}, right{.75f, .625f, true};
    assert(!BeginsSceneTap(left));  // no viewport
    NativeBridge::screenMetrics.publish(5120, 2880);
    assert(!BeginsSceneTap({}));
    modern = false; assert(!BeginsSceneTap(left)); modern = true;
    DesktopControlPreference::gameplayReady = false; assert(!BeginsSceneTap(left));
    DesktopControlPreference::gameplayReady = true;
    resolved = false; assert(!BeginsSceneTap(left)); resolved = true;
    found = false; assert(!BeginsSceneTap(left)); found = true;
    pages.count = 0; assert(!BeginsSceneTap(left));  // stage picker, map or world
    pages.count = 2; assert(!BeginsSceneTap(left));  // ambiguous transition
    pages.count = 1;
    active = false; assert(!BeginsSceneTap(left)); active = true;
    assert(casts == 0);

    assert(BeginsSceneTap(left) && last.x == 1280 && last.y == 1080);
    NativeBridge::screenMetrics.publish(1920, 1080);
    assert(BeginsSceneTap(right) && last.x == 1440 && last.y == 675);
    ui = &page; assert(!BeginsSceneTap(right)); // tutorial or pause button
    ui = nullptr; ok = false; assert(!BeginsSceneTap(left)); // failed UI query
    ok = true;

    // A press belongs to its starting view through release, even if a
    // dialog appears between the press and the end of the UIKit stream.
    DesktopTouchStreamOwnership touches;
    DesktopPrimaryButton mouse;
    int touch = 0;
    for (int end : {3, 4}) {
        const bool scene = BeginsSceneTap(left);
        mouse.event(true, !scene, left);
        assert(!touches.suppress(&touch, 0, !scene));
        ui = &page;
        assert(!touches.suppress(&touch, 1, true));
        assert(!touches.suppress(&touch, end, true));
        mouse.event(false, true, left);
        assert(!mouse.frame(true).down && !mouse.frame().down);
        const bool button = !BeginsSceneTap(left);
        mouse.event(true, button, left);
        assert(touches.suppress(&touch, 0, button));
        ui = nullptr;
        assert(touches.suppress(&touch, 3, false));
        mouse.event(false, true, left);
        assert(mouse.frame().down && !mouse.frame().down);
    }
    puts("Find Fault: active scene, both views, scaling, overlays, cancellation and fresh presses passed");
}
