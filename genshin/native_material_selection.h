#pragma once

namespace NativeMaterialSelection {
using namespace SceneUIProbe;

static bool BeginsSlide(const DesktopPrimaryButton::Point &point) {
    if (!point.valid || !NSThread.isMainThread || !IsModernRuntime() ||
        !DesktopControlPreference::gameplayReady.load() || !TeleportCursorBridge::Resolve()) return false;

    const auto pixels = NativeBridge::screenMetrics.read();
    if (!pixels.width || !pixels.height) return false;

    static void *pickerType = TeleportCursorBridge::TypeObject(
        "Assembly-CSharp.dll", "MoleMole", "MonoItemSlideSelect");
    static void *synthesisType = TeleportCursorBridge::TypeObject(
        "Assembly-CSharp.dll", "MoleMole", "MonoSmeltItemSelect");
    static void *enhancementType = TeleportCursorBridge::TypeObject(
        "Assembly-CSharp.dll", "MoleMole", "MonoEquipSelect");
    static void *parentComponent = TeleportCursorBridge::OneTypeArgument(
        findClass("UnityEngine.CoreModule.dll", "UnityEngine", "Component"), "GetComponentInParent");
    static void *pickerClass = findClass("Assembly-CSharp.dll", "MoleMole", "MonoItemSlideSelect");
    if (!pickerClass || !pickerType || !parentComponent) return false;
    static void *selectArea = NativeCameraPointer::Method(pickerClass, "CheckInSelectArea", "Boolean", {"Vector2"});
    if (!selectArea) return false;

    void *matches = TeleportCursorBridge::Find(pickerType);
    const uint64_t count = matches ? *(uint64_t *)((char *)matches + 24) : 0;
    if (count > 32) return false;

    // The recognizer and its hit area belong to the game. Scope the press to
    // synthesis and enhancement pickers before forwarding the UIKit gesture.
    NativeCameraPointer::Vector2 position{point.x * pixels.width, point.y * pixels.height};
    for (uint64_t i = 0; i < count; ++i) {
        void *picker = ((void **)((char *)matches + 32))[i];
        if (!TeleportCursorBridge::Active(picker)) continue;
        void *args[] = {&position};
        void *inside = Call(selectArea, picker, args);
        if (!inside || !*(bool *)((char *)inside + 16)) continue;
        for (void *type : {synthesisType, enhancementType}) {
            void *parentArgs[] = {type};
            void *owner = type ? Call(parentComponent, picker, parentArgs) : nullptr;
            if (TeleportCursorBridge::Active(owner) && Property(owner, "get_itemSlideSelect") == picker) return true;
        }
    }
    return false;
}
}
