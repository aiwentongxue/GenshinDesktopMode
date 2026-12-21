#pragma once

// The two 3D views listen for a real touch. Menu controls, including those
// floating over a view, continue to use the normal desktop input module.
namespace NativeFindFault {

static bool BeginsSceneTap(const DesktopPrimaryButton::Point &point) {
    if (!point.valid || !NSThread.isMainThread || !IsModernRuntime() ||
        !DesktopControlPreference::gameplayReady.load() || !TeleportCursorBridge::Resolve()) return false;

    static void *pageType = TeleportCursorBridge::TypeObject(
        "Assembly-CSharp.dll", "MoleMole", "MonoFindFaultInLevelPage");
    if (!pageType) return false;
    void *pages = TeleportCursorBridge::Find(pageType);
    if (!pages || *(uint64_t *)((char *)pages + 24) != 1 ||
        !TeleportCursorBridge::Active(*(void **)((char *)pages + 32))) return false;

    // Use the actual press, not the hover from the previous input frame.
    const auto pixels = NativeBridge::screenMetrics.read();
    if (!pixels.width || !pixels.height) return false;
    void *hit = nullptr;
    return NativeCameraPointer::RaycastUI({point.x * pixels.width, point.y * pixels.height}, hit) && !hit;
}
}
