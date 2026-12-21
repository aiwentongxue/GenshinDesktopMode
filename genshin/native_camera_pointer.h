#include "map_flick.h"
#include "map_gesture.h"
#include "drag_geometry.h"

namespace NativeCameraPointer {
using namespace SceneUIProbe;
struct Vector2 {float x,y;};
struct Vector3 {float x,y,z;};
static void (*originalUpdate)(void *,void *),(*originalDisable)(void *,void *);
static void (*swipe)(void *,Vector2,void *),(*speed)(void *,Vector3,void *);
static void *swipeMethod,*speedMethod,*gotoMethod,*dialogsMethod;
static bool installed;
static void *trackedTouch,*trackedCamera;
static DesktopMapGesture drag;
static DesktopDragGeometry capturedGeometry;
static std::atomic<bool> mapActive{false};
static DesktopMapFlick mapFlick;

static void *Method(void *cls,const char *name,const char *result,
                    std::initializer_list<const char *> parameters) {
    void *method=lookup(cls,name,(int)parameters.size(),0);
    if(!method || !ManagedMethodCode(method)) return nullptr;
    auto from=EngineFunction<void *(*)(void *)>(0x10e9bb5e0);
    auto returns=EngineFunction<void *(*)(void *)>(0x10e9bb6e8);
    auto parameter=EngineFunction<void *(*)(void *,unsigned)>(0x10e9bb704);
    if(strcmp(className(from(returns(method))),result)) return nullptr;
    unsigned index=0;
    for(const char *expected:parameters)
        if(strcmp(className(from(parameter(method,index++))),expected)) return nullptr;
    return method;
}
static bool RegisterOnlyPrologue(const void *code) {
    const uint32_t *p=(const uint32_t *)code;
    for(unsigned i=0;i<4;++i) {
        uint32_t op=p[i];
        bool storePair=(op&0x3b400000u)==0x29000000u && ((op>>5)&31)==31;
        bool stackSubtract=(op&0xffc003ffu)==0xd10003ffu;
        bool framePointer=(op&0xffc003ffu)==0x910003fdu;
        bool moveRegister=(op&0xffe0ffe0u)==0xaa0003e0u;
        if(!storePair&&!stackSubtract&&!framePointer&&!moveRegister) return false;
    }
    return true;
}
static void *Trampoline(void *target) {
    if(!RegisterOnlyPrologue(target)) return nullptr;
    void *code=mmap(nullptr,4096,PROT_READ|PROT_WRITE,MAP_ANON|MAP_PRIVATE,-1,0);
    if(code==MAP_FAILED) return nullptr;
    memcpy(code,target,16);
    NativeBridge::AbsoluteJump((char *)code+16,(uintptr_t)target+16);
    sys_icache_invalidate(code,32);
    if(mprotect(code,4096,PROT_READ|PROT_EXEC)) {munmap(code,4096);return nullptr;}
    return code;
}
static void Goto(void *camera,int mode) {
    void *args[]={&mode,nullptr};Call(gotoMethod,camera,args);
}
static void Action(void *touch,size_t offset) {
    void *action=*(void **)((char *)touch+offset);
    if(action) Call(lookup(*(void **)action,"Invoke",0,0),action);
}
static void FinishCameraPan(void *camera) {
    speed(camera,Vector3{},speedMethod);
    Goto(camera,2);
}

// Keep the same camera mode and pan coordinates through mouse-up. The
// physical drag ends immediately; boundary recovery starts after the coast.
static void CoastFrame(void *camera,int height,double now) {
    auto delta=mapFlick.advance(height,now);
    if (delta.x || delta.y) {
        swipe(camera,{delta.x,delta.y},swipeMethod);
    }
    if (!mapFlick.active()) FinishCameraPan(camera);
}
static void StopTracking(void *touch,void *camera) {
    const bool wasDragging=drag.cancel().ended;
    const bool wasCoasting=mapFlick.active();
    mapFlick.cancel();
    if (camera && (wasDragging || wasCoasting)) {
        FinishCameraPan(camera);
        if (wasDragging) Action(touch,80);
    }
    NativeBridge::mapDragActive=false;
}
static bool HasWidget(void *pointer) {
    void *hit=Property(pointer,"get_pointerEnter");
    static void *componentType=TeleportCursorBridge::TypeObject(
        "UnityEngine.CoreModule.dll","UnityEngine","Component");
    for(unsigned depth=0;hit&&depth<16;++depth) {
        void *method=TeleportCursorBridge::OneTypeArgument(*(void **)hit,"GetComponents");
        void *args[]={componentType},*array=Call(method,hit,args);
        uint64_t count=array?*(uint64_t *)((char *)array+24):0;
        if(count>100) return true;
        for(uint64_t i=0;i<count;++i) {
            void *component=((void **)((char *)array+32))[i];if(!component) continue;
            void *cls=*(void **)component;
            auto parent=EngineFunction<void *(*)(void *)>(0x10e9bb608);
            for(unsigned level=0;cls&&level<8;cls=parent(cls),++level) {
                const char *name=className(cls);
                if(!strcmp(name,"Selectable")||!strcmp(name,"ScrollRect")||
                   !strcmp(name,"MonoMapMarkTips")||!strcmp(name,"MonoMapMarkTipsPanel")) return true;
            }
        }
        void *transform=Property(hit,"get_transform");
        transform=Property(transform,"get_parent");hit=Property(transform,"get_gameObject");
    }
    return false;
}
// Raycast the delivered event, not the previous frame's hovered graphic.
// EasyTouch owns the map's UI hit policy, including layer and pin buttons.
static void *easyInstance,*firstUI,*singleClick,*gestureType,*createGesture;
static void *gestureClass;
static size_t positionOffset;
static bool ResolveClicks(void *cls) {
    void *easy=findClass("Assembly-CSharp-firstpass.dll","HedgehogTeam.EasyTouch","EasyTouch");
    gestureClass=findClass("Assembly-CSharp-firstpass.dll","HedgehogTeam.EasyTouch","Gesture");
    void *activator=findClass("mscorlib.dll","System","Activator");
    if(!easy || !gestureClass || !activator)return false;
    positionOffset=ManagedInstanceFieldOffset(gestureClass,"position","Vector2");
    if(positionOffset<16 || positionOffset>512 || positionOffset%alignof(Vector2))return false;
    easyInstance=Method(easy,"get_instance","EasyTouch",{});
    firstUI=Method(easy,"GetFirstUIElement","GameObject",{"Vector2"});
    // The native simple-tap callback checks its gesture validator, dialogs
    // and active input device before forwarding to the page's onClicked.
    if (Is73Runtime() && (!HasManagedField(cls, nullptr, 0x58, "Func`2") ||
                          !HasManagedField(cls, nullptr, 0x60, "MJAILCMJFEE"))) return false;
    singleClick=Method(cls,Is73Runtime()?"KMNKBHIFAMD":"HHCIEFMJCEO","Void",{"Gesture"});
    gestureType=TeleportCursorBridge::TypeObject("Assembly-CSharp-firstpass.dll","HedgehogTeam.EasyTouch","Gesture");
    createGesture=TeleportCursorBridge::OneTypeArgument(activator,"CreateInstance");
    return easyInstance && firstUI && singleClick && gestureType && createGesture;
}
static bool mapClicks;
using Surface=DesktopMapGesture::Surface;
static void *CurrentPointer() {
    char *owner=NativePC::InputOwner();
    void *module=owner?*(void **)(owner+GenshinOffsets().ownerModule):nullptr;
    return module?NativePC::MousePointer(module):nullptr;
}
// A failed raycast must never be interpreted as an unobstructed scene.
static bool RaycastUI(Vector2 point, void *&hit) {
    if (!easyInstance || !firstUI) return false;
    void *easy = Call(easyInstance, nullptr);
    if (!easy) return false;
    void *args[] = {&point}, *exception = nullptr;
    hit = invoke(firstUI, easy, args, &exception);
    return !exception;
}
static Surface SurfaceAt(void *touch,Vector2 point) {
    void *blocked=Call(dialogsMethod,touch);
    if(!blocked || *(bool *)((char *)blocked+16))return Surface::blocked;
    if(!mapClicks) {
        auto pointer=CurrentPointer();
        return pointer && HasWidget(pointer) ? Surface::blocked : Surface::background;
    }
    void *hit=nullptr;
    if(!RaycastUI(point,hit))return Surface::blocked;
    if(diagnosticsEnabled) Log(@"map_surface hit=%@",Name(hit));
    if(!hit)return Surface::background;
    static void *icon=TeleportCursorBridge::TypeObject("Assembly-CSharp.dll","MoleMole","MonoMarkIconRenderer");
    static void *component=TeleportCursorBridge::OneTypeArgument(
        findClass("UnityEngine.CoreModule.dll","UnityEngine","GameObject"),"GetComponent");
    void *typeArgs[]={icon};
    return icon && component && Call(component,hit,typeArgs) ? Surface::marker : Surface::blocked;
}
static void CancelMarkerClick() {
    auto pointer=CurrentPointer();
    if(!pointer)return;
    static void *setter=Method(*(void **)pointer,"set_eligibleForClick","Void",{"Boolean"});
    bool no=false;
    void *args[]={&no};
    Call(setter,pointer,args);
}
static void ClickMap(void *touch,Vector2 point) {
    if(!mapClicks || SurfaceAt(touch,point)!=Surface::background)return;
    void *typeArgs[]={gestureType};
    void *gesture=Call(createGesture,nullptr,typeArgs);
    if(!gesture || *(void **)gesture!=gestureClass)return;
    memcpy((char *)gesture+positionOffset,&point,sizeof(point));
    void *args[]={gesture};
    Call(singleClick,touch,args);
    if(diagnosticsEnabled) Log(@"map_click delivered=1");
}
static int MapContext(void) {return installed?(mapActive?1:0):-1;}
static void Update(void *object,void *method) {
    originalUpdate(object,method);
    char *touch=(char *)object;
    char *context=*(char **)(touch+40);
    static void *lastContextClass;static size_t monoOffset;
    void *contextClass=context?*(void **)context:nullptr;
    if(contextClass!=lastContextClass) {
        lastContextClass=contextClass;monoOffset=0;
        // The map context is identified by its typed view field, never by
        // a game version, region, translated title or obfuscated class name.
        if(contextClass) {
            auto next=EngineFunction<void *(*)(void *,void **)>(0x10e9bb5ec);
            auto flags=EngineFunction<unsigned (*)(void *)>(0x10e9bb694);
            auto offset=EngineFunction<unsigned (*)(void *)>(0x10e9bb69c);
            auto from=EngineFunction<void *(*)(void *)>(0x10e9bb5e0);
            void *it=nullptr;
            while(void *field=next(contextClass,&it))
                if(!(flags(field)&0x10)&&!strcmp(className(from(ManagedFieldType(field))),"MonoInLevelMapPage"))
                    monoOffset=offset(field);
        }
    }
    void *camera=*(void **)(touch+56);
    if(!monoOffset) {
        if(object==trackedTouch) {
            StopTracking(object,camera==trackedCamera?camera:nullptr);
            trackedTouch=trackedCamera=nullptr;
            mapActive=false;
        }
        return;
    }
    void *mono=*(void **)(context+monoOffset);
    static void *monoClass,*activeMethod;
    static bool (*isActive)(void *,void *);
    if(mono&&*(void **)mono!=monoClass) {
        monoClass=*(void **)mono;
        activeMethod=Method(monoClass,"get_isActiveAndEnabled","Boolean",{});
        isActive=activeMethod?(decltype(isActive))ManagedMethodCode(activeMethod):nullptr;
    }
    const bool active=mono && camera && isActive && NativeBridge::nativeDesktopMouseUI &&
        !NativeBridge::controllerInputActive && !NativeBridge::nativeOverlayActive && isActive(mono,activeMethod);
    if (!active && object!=trackedTouch) return;
    const bool held=(NativeBridge::physicalMouseSnapshot.load() & 1)!=0;
    if (trackedTouch && (trackedTouch!=object || trackedCamera!=camera)) {
        StopTracking(object,nullptr);
        drag.held=held;
    }
    trackedTouch=object;trackedCamera=camera;mapActive=active;
    if (!active || !nativeInputManager || !NativeBridge::screenWidth || !NativeBridge::screenHeight) {
        StopTracking(object,camera);
        drag.held=held;
        return;
    }
    if (!held && !drag.held && !mapFlick.active()) return;
    static void *described;
    if(active&&camera!=described) {
        described=camera;
        Log(@"native_camera_mouse map_bound=1 typed_view_offset=%zu camera=%p",monoOffset,camera);
    }
    bool foreground=!pointerCaptureSuspended&&NativeBridge::IsForeground();
    float x=*(float *)(nativeInputManager+0xd0),y=*(float *)(nativeInputManager+0xd4);
    const auto [w,h]=NativeBridge::screenMetrics.read();
    CGRect bounds{};
    const bool inside=GameContentBounds(bounds) && ((mapFlick.active() && !held) || (x>=0&&y>=0&&x<w&&y<h));
    bool available=active&&foreground&&WantsVisibleCursor()&&inside;
    const bool fresh=held&&!drag.held;
    if(fresh&&available)available=capturedGeometry.capture(w,h,bounds.size.width,bounds.size.height);
    else if(drag.armed)available=available&&capturedGeometry.matches(w,h,bounds.size.width,bounds.size.height);
    const double frameTime=NativeBridge::mapFrameTime.load();
    const double now=frameTime>0 ? frameTime : CACurrentMediaTime();
    const auto focus=NativeBridge::mapFocusRevision.load();
    const bool sameViewport=capturedGeometry.matches(w,h,bounds.size.width,bounds.size.height);
    if (mapFlick.active()) {
        if (!held && available && sameViewport && focus==drag.revision) {
            CoastFrame(camera,h,now);
            return;
        }
        mapFlick.cancel();
        FinishCameraPan(camera);
    }
    if (fresh) {
        mapFlick.begin(now);
        drag.revision=focus;
    }
    const bool released=!held && available && sameViewport && focus==drag.revision &&
        NativeBridge::mapReleased.load();
    const auto target=fresh && available ? SurfaceAt(object,{x,y}) : Surface::blocked;
    auto step=drag.update(held,available,target,focus,x,y,
        released,NativeBridge::mapMoved.load());
    if (step.click) {
        ClickMap(object,{x,y});
        return;
    }
    if (step.cancelMarkerClick) CancelMarkerClick();
    if (step.began) {
        speed(camera,Vector3{},speedMethod);
        Goto(camera,1);
        Action(object,72);
        NativeBridge::mapDragActive=true;
    }
    const float dx=step.x, dy=step.y;
    if (drag.dragging || dx || dy) mapFlick.dragFrame(dx,dy,h,now);
    if (dx || dy) swipe(camera,{dx,dy},swipeMethod);
    if (step.ended) {
        const bool coast=released && mapFlick.release(now);
        if (!coast) FinishCameraPan(camera);
        Action(object,80);
        NativeBridge::mapDragActive=false;
        if (coast) CoastFrame(camera,h,now);
    }
}
static void Disable(void *object,void *method) {
    if(object==trackedTouch) {
        void *camera=*(void **)((char *)object+56);
        StopTracking(object,camera==trackedCamera?camera:nullptr);
        trackedTouch=trackedCamera=nullptr;
        mapActive=false;
    }
    originalDisable(object,method);
}
static bool TryInstall(void) {
    if(installed) return true;
    if(!NativeBridge::enabled||!NativeBridge::frames.load()) return false;
    void *cls=findClass("Assembly-CSharp.dll","MoleMole","MonoExUITouch");
    void *cam=findClass("Assembly-CSharp.dll","MoleMole","MonoExUICamera");
    if(!cls||!cam) return false;
    // Validate every field used by this optional adapter against runtime
    // metadata. An unrecognized layout leaves the accepted R37 path intact.
    if(!HasManagedField(cls,nullptr,40,UIPageClassName())||
       !HasManagedField(cls,nullptr,56,"MonoExUICamera")||
       !HasManagedField(cls,nullptr,72,"Action")||!HasManagedField(cls,nullptr,80,"Action")) return false;
    void *update=Method(cls,"Update","Void",{}),*disable=Method(cls,"OnDisable","Void",{});
    dialogsMethod=Method(cls,"HasDialogsAtTop","Boolean",{});
    swipeMethod=Method(cam,"SwipeCamera","Void",{"Vector2"});
    speedMethod=Method(cam,"SetCameraSpeed","Void",{"Vector3"});
    gotoMethod=Method(cam,"GotoState","Void",{Is73Runtime()?"OBGKJOONNNM":"HLLEANAOOGC","Object"});
    if(!update||!disable||!dialogsMethod||!swipeMethod||!speedMethod||!gotoMethod) return false;
    void *targets[]={(void *)ManagedMethodCode(update),(void *)ManagedMethodCode(disable)};
    uint8_t saved[2][16];
    for(unsigned i=0;i<2;++i) {
        if(!RegisterOnlyPrologue(targets[i])) return false;
        memcpy(saved[i],targets[i],16);
    }
    originalUpdate=(void (*)(void *,void *))Trampoline(targets[0]);
    originalDisable=(void (*)(void *,void *))Trampoline(targets[1]);
    if(!originalUpdate||!originalDisable) return false;
    void *replacements[]={(void *)Update,(void *)Disable};
    for(unsigned i=0;i<2;++i) {
        uint8_t jump[16];NativeBridge::AbsoluteJump(jump,(uintptr_t)replacements[i]);
        if(!NativeBridge::PatchCode(targets[i],jump,16)) {
            for(unsigned j=0;j<=i;++j) NativeBridge::PatchCode(targets[j],saved[j],16);
            return false;
        }
    }
    swipe=(decltype(swipe))ManagedMethodCode(swipeMethod);
    speed=(decltype(speed))ManagedMethodCode(speedMethod);
    mapClicks=ResolveClicks(cls);
    installed=true;NativeBridge::nativePointerGestures=true;
    NativeBridge::mapContextReader=MapContext;
    Log(@"native_camera_mouse installed=1 map=1 generic_ui=pointer_event_data virtual_touch=0 clicks=%d",mapClicks);
    return true;
}
}
