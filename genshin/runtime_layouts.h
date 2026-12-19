#pragma once
#include "runtime_layout_73.h"

enum class GenshinRuntimeLayout { Unsupported, MainlandInput, GlobalInput, ModernInput, GlobalModernInput,
                                  Mainland73, Global73 };
struct GenshinManagedOffsets {
    size_t ownerStatic,uiStatic,ownerEventSystem,ownerModule,ownerHybrid,ownerGameInput,ownerInputMode;
    size_t inputPlayer,inputManager,playerControllers,uiLayout;
    size_t wheelInputMode,wheelMono,wheelPosition,wheelSelected,monoCursor;
};
static constexpr GenshinManagedOffsets GenshinMainlandOffsets={
    0x8bf0,0x8c50,72,240,120,184,340,64,208,24,832,0x288,0x258,0x290,0x29c,248};
static constexpr GenshinManagedOffsets GenshinGlobalOffsets={
    0x8bc0,0x8b40,24,48,240,208,304,32,168,32,800,0x28c,0x230,0x290,0x298,248};
static constexpr GenshinManagedOffsets GenshinModernOffsets={
    0x8da0,0x8d90,184,288,240,56,304,144,184,32,912,636,568,644,632,248};
static constexpr GenshinManagedOffsets GenshinGlobalModernOffsets={
    0x8e60,0x8c00,80,184,72,192,368,72,80,24,828,672,552,688,652,248};
static constexpr GenshinManagedOffsets GenshinMainland73Offsets={
    0x8e50,0x9010,0xe8,0x68,0x88,0x110,0x16c,0x88,0xd0,0x20,0x394,0x298,0x220,0x274,0x290,248};
static constexpr GenshinManagedOffsets GenshinGlobal73Offsets={
    0x8f50,0x9200,0x120,0x40,0x80,0xb8,0x178,0x98,0x60,0x18,0x37c,0x2b0,0x250,0x2b4,0x298,248};

static constexpr bool GenshinUses73Layout(GenshinRuntimeLayout layout) {
    return layout==GenshinRuntimeLayout::Mainland73 || layout==GenshinRuntimeLayout::Global73;
}
static constexpr bool GenshinUsesGlobalLayout(GenshinRuntimeLayout layout) {
    return layout==GenshinRuntimeLayout::GlobalInput || layout==GenshinRuntimeLayout::GlobalModernInput ||
           layout==GenshinRuntimeLayout::Global73;
}
// Region and layout are inseparable. Do not fall back to a previous ABI for
// features that have no profile for the running executable.
template <class T>
static constexpr const T *GenshinSelectFeatureProfile(GenshinRuntimeLayout layout,
        const T &cn72, const T &global72, const T &cn73, const T &global73) {
    switch (layout) {
        case GenshinRuntimeLayout::ModernInput: return &cn72;
        case GenshinRuntimeLayout::GlobalModernInput: return &global72;
        case GenshinRuntimeLayout::Mainland73: return &cn73;
        case GenshinRuntimeLayout::Global73: return &global73;
        default: return nullptr;
    }
}
static constexpr unsigned GenshinMethodCodeWord(GenshinRuntimeLayout layout) {
    return layout==GenshinRuntimeLayout::ModernInput || layout==GenshinRuntimeLayout::Mainland73 ? 0 : 1;
}
static constexpr unsigned GenshinMethodFlagsOffset(GenshinRuntimeLayout layout) {
    return layout==GenshinRuntimeLayout::ModernInput?0x2c:0x28;
}
static constexpr bool GenshinModernKeyboardPolicy(GenshinRuntimeLayout layout) {
    return GenshinUses73Layout(layout) || layout==GenshinRuntimeLayout::ModernInput ||
           layout==GenshinRuntimeLayout::GlobalModernInput;
}

// Keep code and offsets in a single profile. Never mix a matching input
// stub from one client with the object layout or class table from another.
struct GenshinModernProfile {
    GenshinRuntimeLayout layout;
    const GenshinAddressBinding *bindings;
    const GenshinRuntimePattern *patterns;
    size_t count;
    const GenshinManagedOffsets *offsets;
    template<size_t B, size_t P>
    constexpr GenshinModernProfile(GenshinRuntimeLayout l, const GenshinAddressBinding (&b)[B],
                                   const GenshinRuntimePattern (&p)[P], const GenshinManagedOffsets &o)
        : layout(l), bindings(b), patterns(p), count(P), offsets(&o) {
        static_assert(B == P+1, "one data binding and one fingerprint for each code binding");
    }
    constexpr uintptr_t resolve(uintptr_t logical) const {
        for(size_t i=0;i<=count;++i) if(bindings[i].logical==logical) return bindings[i].actual;
        return 0;
    }
};
static constexpr GenshinModernProfile GenshinModernProfiles[] = {
    {GenshinRuntimeLayout::Mainland73,GenshinMainland73AddressBindings,GenshinMainland73RuntimePatterns,GenshinMainland73Offsets},
    {GenshinRuntimeLayout::Global73,GenshinGlobal73AddressBindings,GenshinGlobal73RuntimePatterns,GenshinGlobal73Offsets},
    {GenshinRuntimeLayout::ModernInput,GenshinModernAddressBindings,GenshinModernRuntimePatterns,GenshinModernOffsets},
    {GenshinRuntimeLayout::GlobalModernInput,GenshinGlobalModernAddressBindings,GenshinGlobalModernRuntimePatterns,GenshinGlobalModernOffsets},
};
static constexpr const GenshinModernProfile *GenshinProfileForLayout(GenshinRuntimeLayout layout) {
    for(const auto &p:GenshinModernProfiles) if(p.layout==layout) return &p;
    return nullptr;
}

template<class Reader>
static GenshinRuntimeLayout SelectGenshinRuntimeLayout(Reader reader,uintptr_t &mismatch) {
    for(const auto &p:GenshinModernProfiles)
        if(MatchesGenshinRuntimeLayout(p.patterns,p.count,reader,mismatch,p.resolve(0x115644a70))) return p.layout;
    if(MatchesGenshinRuntimeLayout(GenshinRuntimePatterns,
            sizeof(GenshinRuntimePatterns)/sizeof(GenshinRuntimePatterns[0]),reader,mismatch))
        return GenshinRuntimeLayout::MainlandInput;
    if(MatchesGenshinRuntimeLayout(GenshinGlobalRuntimePatterns,
            sizeof(GenshinGlobalRuntimePatterns)/sizeof(GenshinGlobalRuntimePatterns[0]),
            reader,mismatch,0x11551c120)) return GenshinRuntimeLayout::GlobalInput;
    return GenshinRuntimeLayout::Unsupported;
}
static uintptr_t ResolveGenshinAddress(GenshinRuntimeLayout layout,uintptr_t logical) {
    if(layout==GenshinRuntimeLayout::MainlandInput) return logical;
    if(layout==GenshinRuntimeLayout::GlobalInput)
        for(auto binding:GenshinGlobalAddressBindings)
            if(binding.logical==logical) return binding.actual;
    if(const auto *p=GenshinProfileForLayout(layout)) return p->resolve(logical);
    return 0;
}
static const GenshinRuntimePattern *GenshinExpectedPattern(GenshinRuntimeLayout layout,uintptr_t logical) {
    uintptr_t actual=ResolveGenshinAddress(layout,logical);
    if(layout==GenshinRuntimeLayout::MainlandInput) {
        for(const auto &p:GenshinRuntimePatterns) if(p.address==actual) return &p;
    } else if(layout==GenshinRuntimeLayout::GlobalInput) {
        for(const auto &p:GenshinGlobalRuntimePatterns) if(p.address==actual) return &p;
    } else if(const auto *p=GenshinProfileForLayout(layout)) {
        for(size_t i=0;i<p->count;++i) if(p->patterns[i].address==actual) return &p->patterns[i];
    }
    return nullptr;
}
