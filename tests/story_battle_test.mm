#import <Foundation/Foundation.h>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstring>
#include "../genshin/primary_button.h"
#include "../genshin/pointer_touch.h"
#include "../genshin/screen_metrics.h"

namespace Fixture {
    static int pageType, page, other, hit, transform, component, parent, piece, modal;
    static bool runtime = true, resolved = true, enabled = true, found = true;
    static bool rayOK = true, hasTransform = true;
    static void *graphic = nullptr, *owner = nullptr;
    static struct { void *header[3]; uint64_t count; void *first; } pages{{}, 1, &page};
}
static bool Is73Runtime() { return Fixture::runtime; }
namespace NativeBridge { static DesktopScreenMetrics screenMetrics; }
namespace DesktopControlPreference { static std::atomic<bool> gameplayReady{true}; }
namespace SceneUIProbe {
    using namespace Fixture;
    static void *findClass(const char *assembly, const char *space, const char *name) {
        assert(!strcmp(assembly, "UnityEngine.CoreModule.dll") && !strcmp(space, "UnityEngine"));
        assert(!strcmp(name, "Component"));
        return &component;
    }
    static void *Property(void *object, const char *property) {
        assert(!strcmp(property, "get_transform"));
        if (object == &piece || object == &modal) return object;
        assert(object == &hit);
        return hasTransform ? &transform : nullptr;
    }
    static void *Call(void *method, void *object, void **args) {
        assert(method == &parent && args[0] == &pageType);
        if (object == &piece || object == &modal) return nullptr;
        assert(object == &transform);
        return owner;
    }
}
namespace TeleportCursorBridge {
    using namespace Fixture;
    static bool Resolve() { return resolved; }
    static void *TypeObject(const char *assembly, const char *space, const char *name) {
        assert(!strcmp(assembly, "Assembly-CSharp.dll") && !strcmp(space, "MoleMole"));
        assert(!strcmp(name, "MonoInLevelSCRQBattle2DPage"));
        return &pageType;
    }
    static void *OneTypeArgument(void *cls, const char *name) {
        assert(cls == &component && !strcmp(name, "GetComponentInParent"));
        return &parent;
    }
    static void *Find(void *type) { assert(type == &pageType); return found ? &pages : nullptr; }
    static bool Active(void *object) { return enabled && object == &page; }
}
namespace NativeCameraPointer {
    struct Vector2 { float x, y; };
    static Vector2 last;
    static unsigned casts = 0;
    static bool RaycastUI(Vector2 p, void *&ui) {
        ++casts;
        last = p;
        ui = Fixture::graphic;
        return Fixture::rayOK;
    }
}
#include "../genshin/native_story_battle.h"

int main() {
    using namespace Fixture;
    using NativeStoryBattle::BeginsGesture;
    const DesktopPrimaryButton::Point board{.375f, .75f, true}, avatar{.5f, .0625f, true};
    assert(!BeginsGesture(board));
    NativeBridge::screenMetrics.publish(3456, 2160);
    assert(!BeginsGesture({}) && !BeginsGesture({NAN, .5f, true}));
    assert(!BeginsGesture({.25f, 1.01f, true}) && !BeginsGesture({-.01f, .9f, true}));
    runtime = false; assert(!BeginsGesture(board)); runtime = true;
    DesktopControlPreference::gameplayReady = false; assert(!BeginsGesture(board));
    DesktopControlPreference::gameplayReady = true;
    resolved = false; assert(!BeginsGesture(board)); resolved = true;
    found = false; assert(!BeginsGesture(board)); found = true;
    pages.count = 0; assert(!BeginsGesture(board)); // world map, shooting, results
    pages.count = 2; assert(!BeginsGesture(board));
    pages.count = 1;
    enabled = false; assert(!BeginsGesture(board)); enabled = true;
    assert(NativeCameraPointer::casts == 0);
    rayOK = false; assert(!BeginsGesture(board)); rayOK = true;
    assert(BeginsGesture(board));
    assert(NativeCameraPointer::last.x == 1296 && NativeCameraPointer::last.y == 1620);

    NativeBridge::screenMetrics.publish(1920, 1080);
    graphic = &hit;
    owner = &page;
    assert(BeginsGesture(avatar));
    assert(NativeCameraPointer::last.x == 960 && NativeCameraPointer::last.y == 67.5f);
    hasTransform = false; assert(!BeginsGesture(avatar)); hasTransform = true;
    graphic = &piece; // MonoSCRQBattlePiece under MonoSCRQBattleMapUI3DManager
    assert(!BeginsGesture(board));
    graphic = &modal;
    assert(!BeginsGesture(avatar));
    graphic = &hit;
    owner = nullptr; assert(!BeginsGesture(avatar)); // no matching ancestor
    owner = &other; assert(!BeginsGesture(avatar)); // different page instance

    DesktopTouchStreamOwnership touches;
    DesktopPrimaryButton mouse;
    int touch = 0;
    for (int end : {3, 4}) {
        graphic = nullptr;
        bool native = BeginsGesture(board);
        mouse.primaryEvent(true, !native, board, false, 1920, 1080, {});
        assert(!touches.suppress(&touch, 0, !native));
        assert(!mouse.frame(true).down);
        graphic = &piece; // drag over a unit without transferring ownership
        assert(!touches.suppress(&touch, 1, true));
        assert(!touches.suppress(&touch, end, true));
        mouse.primaryEvent(false, true, avatar, false, 1920, 1080, {});
        assert(!mouse.frame().down);
        const bool desktop = !BeginsGesture(avatar);
        mouse.event(true, desktop, avatar);
        assert(touches.suppress(&touch, 0, desktop));
        graphic = nullptr;
        assert(touches.suppress(&touch, 1, false));
        assert(touches.suppress(&touch, end, false));
        mouse.event(false, true, avatar);
        assert(mouse.frame().down && !mouse.frame().down);
    }
    puts("Story battle: page ownership, board, portraits, overlays, drag, cancel and release passed");
}
