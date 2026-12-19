#pragma once

namespace NativeHousingEditor {
using namespace SceneUIProbe;

static void *ActivePage() {
    if(!NSThread.isMainThread || !IsModernRuntime() || !DesktopControlPreference::gameplayReady.load()) return nullptr;
    static void *editorType;
    static void *finder;
    if(!editorType) editorType=TeleportCursorBridge::TypeObject("Assembly-CSharp.dll","MoleMole","MonoHomeworldEditorPage");
    if(!finder) finder=TeleportCursorBridge::OneTypeArgument(
        findClass("UnityEngine.CoreModule.dll","UnityEngine","Object"),"FindObjectsOfType");
    if(!editorType || !finder) return nullptr;
    void *args[]={editorType},*matches=Call(finder,nullptr,args);
    uint64_t count=matches?*(uint64_t *)((char *)matches+24):0;
    if(count>16) return nullptr;
    for(uint64_t i=0;i<count;++i) {
        void *page=((void **)((char *)matches+32))[i];
        if(TeleportCursorBridge::Active(page)) return page;
    }
    return nullptr;
}

static void RepairMoveHints(void *page) {
    void *root=Property(page,"get_transform");
    void *keys=DesktopUIGeometry::Child(root,
        "GrpHomeWorldEditor/GrpBrowse/Bottom/CameraMove_PC/Content/SlotKey/Key_PC");
    if(!keys || !Bool(Property(keys,"get_gameObject"),"get_activeInHierarchy")) return;

    void *textClass=findClass("UnityEngine.UI.dll","UnityEngine.UI","Text");
    if(!textClass) return;
    static void *textType=TeleportCursorBridge::TypeObject("UnityEngine.UI.dll","UnityEngine.UI","Text");
    static void *getComponent=TeleportCursorBridge::OneTypeArgument(
        findClass("UnityEngine.CoreModule.dll","UnityEngine","Component"),"GetComponent");
    static void *setText=ControlDevice::Method(textClass,"set_text","Void",{"String"});
    if(!textType || !getComponent || !setText) return;

    for(char key : {'W','A','S','D'}) {
        char path[]="Key_W/Content/Text", label[]={key,0};
        path[4]=key;
        void *transform=DesktopUIGeometry::Child(keys,path),*args[]={textType};
        void *text=transform?Call(getComponent,transform,args):nullptr;
        // The iOS content defaults these four PC labels to Return.
        if(!text || ![String(Property(text,"get_text")) isEqualToString:@"Enter"]) continue;
        void *value=EngineFunction<void *(*)(const char *)>(0x10e9bb794)(label);
        void *textArgs[]={value};
        if(value) ControlDevice::VoidCall(setText,text,textArgs);
    }
}

static void Install() {
    if(!IsModernRuntime()) return;
    [NSTimer scheduledTimerWithTimeInterval:0.5 repeats:YES block:^(NSTimer *) {
        if(!NativeBridge::nativeDesktopMouseUI.load() || NativeBridge::nativeOverlayActive.load() ||
           NativeBridge::controllerInputActive.load() || !NativeBridge::IsForeground() ||
           !WantsVisibleCursor() || NativeBridge::DirectMapOpen()) return;
        if(void *page=ActivePage()) RepairMoveHints(page);
    }];
}
}
