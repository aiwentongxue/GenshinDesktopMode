#include "codex_profiles.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using Layout=GenshinRuntimeLayout;

static void check(Layout layout,const CodexProfiles::Profile &expected) {
    const auto *profile=CodexProfiles::Select(layout);
    assert(profile==&expected);
    for(const auto *method:{&profile->click,&profile->drag,&profile->delta}) {
        auto image=*method;
        auto read=[&](uintptr_t address,size_t size,bool writable) -> const uint8_t * {
            return !writable && address==image.address && size==sizeof(image.code) ? image.code : nullptr;
        };
        assert(CodexProfiles::Body(*method,read)==image.code);
        for(size_t i=0;i<sizeof(image.code);++i) {
            image.code[i]^=1;
            assert(!CodexProfiles::Body(*method,read));
            image.code[i]^=1;
        }
        image.address+=4;
        assert(!CodexProfiles::Body(*method,read));
    }
}

int main() {
    check(Layout::ModernInput,CodexProfiles::mainland72);
    check(Layout::GlobalModernInput,CodexProfiles::global72);
    check(Layout::Mainland73,CodexProfiles::mainland73);
    check(Layout::Global73,CodexProfiles::global73);
    for(Layout other:{Layout::Unsupported,Layout::MainlandInput,Layout::GlobalInput})
        assert(!CodexProfiles::Select(other));
    std::puts("Archive carousel: all four layouts, every entry byte, missing code and unsupported layouts passed");
}
