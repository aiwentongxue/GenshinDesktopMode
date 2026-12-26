#pragma once

// The open character picker dismisses itself on a scene touch. Sending the
// same press to the desktop model picker would also start a rotation or pick
// a relic. Resolve the dialog and its scroller anew for this press.
namespace NativeCharacterList {
using namespace SceneUIProbe;

static void *UniqueActive(void *type) {
    void *items = type ? TeleportCursorBridge::Find(type) : nullptr;
    if (!items || *(uint64_t *)((char *)items + 24) != 1) return nullptr;
    void *item = *(void **)((char *)items + 32);
    return TeleportCursorBridge::Active(item) ? item : nullptr;
}

static bool RightOfList(void *scroller, WheelBridge::Vector2 screen) {
    if (!WheelBridge::Prepare()) return false;
    void *view = Property(scroller, "get_transform");
    void *box = Property(view, "get_rect");
    if (!box) return false;
    WheelBridge::Rect rect;
    memcpy(&rect, (char *)box + 16, sizeof rect);
    if (!(rect.width > 1 && rect.height > 1) || !std::isfinite(rect.x + rect.width)) return false;

    // Use the canvas that projects the list, including scaled or letterboxed
    // views. The margins and the number of portrait columns can change.
    void *canvas = nullptr;
    void *node = view;
    for (unsigned depth = 0; depth < 24 && node && !canvas; ++depth, node = Property(node, "get_parent"))
        canvas = TeleportCursorBridge::Component(node, TeleportCursorBridge::canvasType);
    if (!canvas) return false;
    void *root = Property(canvas, "get_rootCanvas");
    void *camera = Property(root ? root : canvas, "get_worldCamera");
    WheelBridge::Vector2 local{};
    void *args[] = {view, &screen, camera, &local};
    void *ok = Call(WheelBridge::screenToLocal, nullptr, args);
    return ok && *(bool *)((char *)ok + 16) && std::isfinite(local.x) && std::isfinite(local.y) &&
        local.x > rect.x + rect.width;
}

static bool BeginsDismissal(const DesktopPrimaryButton::Point &point) {
    if (!point.valid || !(point.x >= 0 && point.x <= 1 && point.y >= 0 && point.y <= 1) ||
        !NSThread.isMainThread || !IsModernRuntime() || !DesktopControlPreference::gameplayReady.load() ||
        !TeleportCursorBridge::Resolve()) return false;
    static void *dialogType = TeleportCursorBridge::TypeObject(
        "Assembly-CSharp.dll", "MoleMole", "MonoCharacterSelectDialog");
    void *dialog = UniqueActive(dialogType);
    if (!dialog) return false;
    static void *pageType = TeleportCursorBridge::TypeObject(
        "Assembly-CSharp.dll", "MoleMole", "MonoCharacterPage");
    if (!UniqueActive(pageType)) return false;
    void *scroller = Property(dialog, "get_avatarPanel");
    if (!TeleportCursorBridge::Active(scroller)) return false;

    const auto pixels = NativeBridge::screenMetrics.read();
    if (pixels.width <= 0 || pixels.height <= 0) return false;
    const float x = point.x * pixels.width, y = point.y * pixels.height;
    void *hit = nullptr;
    return NativeCameraPointer::RaycastUI({x, y}, hit) && !hit && RightOfList(scroller, {x, y});
}
}
