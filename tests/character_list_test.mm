#import <Foundation/Foundation.h>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstring>
#include "../genshin/primary_button.h"
#include "../genshin/screen_metrics.h"
#include "../genshin/pointer_touch.h"

static bool modern = true;
static bool IsModernRuntime() { return modern; }
namespace NativeBridge { static DesktopScreenMetrics screenMetrics; }
namespace DesktopControlPreference { static std::atomic<bool> gameplayReady{true}; }
namespace Fixture {
    struct Node { int tag; };
    static Node page, dialog, panel, view, layer, canvas, root, camera, hit;
    static bool showDialog = true, showPage = true, showList = true, projected = true;
    static bool covered = false, raycast = true, ready = true, hasCanvas = true;
    static int calls = 0;
    template <class T> struct Box { void *header[2]; T value; };
}
namespace WheelBridge {
    struct Vector2 { float x, y; };
    struct Rect { float x, y, width, height; };
    static int fn;
    static void *screenToLocal = &fn;
    static bool Prepare() { return Fixture::ready; }
}
namespace SceneUIProbe {
    using namespace Fixture;
    static Box<WheelBridge::Rect> rect{{}, {-100, -500, 510, 1000}};
    static void *Property(void *o, const char *p) {
        if (o == &dialog && !strcmp(p, "get_avatarPanel")) return &panel;
        if (o == &panel && !strcmp(p, "get_transform")) return &view;
        if (o == &view && !strcmp(p, "get_rect")) return &rect;
        if (o == &view && !strcmp(p, "get_parent")) return &layer;
        if (o == &canvas && !strcmp(p, "get_rootCanvas")) return &root;
        if (o == &root && !strcmp(p, "get_worldCamera")) return &camera;
        return nullptr;
    }
    static Box<bool> success{};
    static void *Call(void *m, void *o, void **args) {
        assert(m == WheelBridge::screenToLocal && !o && args[0] == &view && args[2] == &camera);
        const auto &pt = *static_cast<WheelBridge::Vector2 *>(args[1]);
        auto size = NativeBridge::screenMetrics.read();
        *static_cast<WheelBridge::Vector2 *>(args[3]) = {pt.x * 1000 / size.width, pt.y * 1000 / size.height};
        success.value = projected;
        return &success;
    }
}
namespace TeleportCursorBridge {
    using namespace Fixture;
    static struct Matches { void *header[3]; uint64_t count; void *first; }
        dialogs{{}, 1, &dialog}, pages{{}, 1, &page};
    static void *canvasType = &canvas;
    static bool Resolve() { return ready; }
    static void *TypeObject(const char *assembly, const char *space, const char *name) {
        assert(!strcmp(assembly, "Assembly-CSharp.dll") && !strcmp(space, "MoleMole"));
        if (!strcmp(name, "MonoCharacterSelectDialog")) return &dialogs;
        assert(!strcmp(name, "MonoCharacterPage"));
        return &pages;
    }
    static void *Find(void *type) { return type; }
    static bool Active(void *o) {
        return (o == &dialog && showDialog) || (o == &page && showPage) || (o == &panel && showList);
    }
    static void *Component(void *o, void *type) {
        assert(type == canvasType);
        return o == &layer && hasCanvas ? &canvas : nullptr;
    }
}
namespace NativeCameraPointer {
    struct Vector2 { float x,y; };
    static Vector2 last{};
    static bool RaycastUI(Vector2 screen, void *&item) {
        ++Fixture::calls;
        last = screen;
        item = Fixture::covered ? &Fixture::hit : nullptr;
        return Fixture::raycast;
    }
}
#include "../genshin/native_character_list.h"

int main() {
    using namespace Fixture;
    using namespace TeleportCursorBridge;
    using NativeCharacterList::BeginsDismissal;
    const DesktopPrimaryButton::Point outside{.75f,.25f,true}, inside{.3f,.25f,true};
    assert(!BeginsDismissal(outside));
    NativeBridge::screenMetrics.publish(3456,2160);
    assert(!BeginsDismissal({}) && !BeginsDismissal({NAN,0,true}) && !BeginsDismissal({.7f,1.1f,true}));
    modern=false; assert(!BeginsDismissal(outside)); modern=true;
    ready=false; assert(!BeginsDismissal(outside)); ready=true;
    DesktopControlPreference::gameplayReady=false; assert(!BeginsDismissal(outside));
    DesktopControlPreference::gameplayReady=true;
    showDialog=false; assert(!BeginsDismissal(outside)); showDialog=true;
    dialogs.count=2; assert(!BeginsDismissal(outside)); dialogs.count=1;
    pages.count=0; assert(!BeginsDismissal(outside)); pages.count=1;
    showPage=false; assert(!BeginsDismissal(outside)); showPage=true;
    showList=false; assert(!BeginsDismissal(outside)); showList=true;
    assert(!calls && !BeginsDismissal(inside));
    assert(BeginsDismissal(outside));
    assert(NativeCameraPointer::last.x==2592 && NativeCameraPointer::last.y==540);
    NativeBridge::screenMetrics.publish(1920,1080);
    assert(BeginsDismissal(outside) && NativeCameraPointer::last.x==1440);
    covered=true; assert(!BeginsDismissal(outside)); covered=false;
    raycast=false; assert(!BeginsDismissal(outside)); raycast=true;
    projected=false; assert(!BeginsDismissal(outside)); projected=true;
    hasCanvas=false; assert(!BeginsDismissal(outside)); hasCanvas=true;
    SceneUIProbe::rect.value.width=850; assert(!BeginsDismissal(outside));
    SceneUIProbe::rect.value.width=NAN; assert(!BeginsDismissal(outside));
    SceneUIProbe::rect.value.width=510;
    DesktopPrimaryButton mouse;
    DesktopTouchStreamOwnership touch;
    int finger = 0;
    bool scene=BeginsDismissal(outside);
    mouse.event(true,!scene,outside);
    assert(!touch.suppress(&finger,0,!scene));
    showDialog=false;
    assert(!touch.suppress(&finger,3,true));
    mouse.event(false,true,outside);
    assert(!mouse.frame(true).down&&!mouse.frame().down);
    assert(!BeginsDismissal(outside)); // immediate model interactions resume
    puts("Character list: live viewport, occlusion, ambiguous pages and touch ownership passed");
}
