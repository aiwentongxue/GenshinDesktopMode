#pragma once

// The story's 2D battle has its own touch surface. Decide once on mouse-down
// so the same Catalyst stream can cross a portrait while panning the board.
namespace NativeStoryBattle {
using namespace SceneUIProbe;

static bool BeginsGesture(const DesktopPrimaryButton::Point &point) {
    if (!point.valid || !(point.x >= 0 && point.x <= 1 && point.y >= 0 && point.y <= 1) ||
        !NSThread.isMainThread || !Is73Runtime() || !DesktopControlPreference::gameplayReady.load() ||
        !TeleportCursorBridge::Resolve()) return false;

    static void *pageType = TeleportCursorBridge::TypeObject(
        "Assembly-CSharp.dll", "MoleMole", "MonoInLevelSCRQBattle2DPage");
    void *pages = pageType ? TeleportCursorBridge::Find(pageType) : nullptr;
    if (!pages || *(uint64_t *)((char *)pages + 24) != 1) return false;
    void *page = *(void **)((char *)pages + 32);
    if (!TeleportCursorBridge::Active(page)) return false;

    const auto pixels = NativeBridge::screenMetrics.read();
    if (pixels.width <= 0 || pixels.height <= 0) return false;
    void *hit = nullptr;
    if (!NativeCameraPointer::RaycastUI({point.x * pixels.width, point.y * pixels.height}, hit)) return false;
    if (!hit) return true;

    // The portrait strip and animated board overlay belong to this page.
    // Pieces have their own 3D canvas and Button. Keep their desktop clicks,
    // as well as dialogs and other layers outside the page hierarchy.
    static void *parent = TeleportCursorBridge::OneTypeArgument(
        findClass("UnityEngine.CoreModule.dll", "UnityEngine", "Component"), "GetComponentInParent");
    void *transform = Property(hit, "get_transform");
    void *args[] = {pageType};
    return parent && transform && Call(parent, transform, args) == page;
}
}
