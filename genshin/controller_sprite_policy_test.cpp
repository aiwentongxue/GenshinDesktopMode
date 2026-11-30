#include "controller_sprite_policy.h"
#include <cassert>
#include <initializer_list>

int main() {
    using namespace DesktopControllerUI;
    using namespace DesktopControllerSprites;

    assert(Resolve(Model::Xbox, Transport::USB) == Skin::Xbox);
    assert(Resolve(Model::DualSense, Transport::USB) == Skin::PSWhite);
    assert(Resolve(Model::DualSense, Transport::Bluetooth) == Skin::PSColored);
    assert(Resolve(Model::Unknown, Transport::Unknown) == Skin::Native);

    assert(!strcmp(Replacement("UI_KeyXbox_0", Skin::PSWhite), "UI_KeyPs5_1"));
    assert(!strcmp(Replacement("UI_KeyXbox_1", Skin::PSColored), "UI_KeyPs4_2"));
    assert(!strcmp(Replacement("UI_KeyXbox_Back", Skin::PSWhite), "UI_KeyPs5_13"));
    assert(!strcmp(Replacement("UI_KeyXbox_2", Skin::PSWhite), "UI_KeyPs5_0"));
    assert(!strcmp(Replacement("UI_KeyXbox_RB", Skin::PSWhite), "UI_KeyPs4_5"));
    assert(!strcmp(Replacement("UI_KeyXbox_RT", Skin::PSColored), "UI_KeyPs4_7"));
    assert(!strcmp(Replacement("UI_KeyXbox_Start", Skin::PSWhite), "UI_KeyPs5_Option"));
    for (Skin skin : {Skin::Native, Skin::Xbox, Skin::PSColored, Skin::PSWhite}) {
        for (const char *key : {"UI_KeyXbox_99", "UI_KeyPs4_00",
                                "UI_KeyPs4_1_suffix", "UI_KeyKeyboard_F", "?", ""}) {
            assert(Replacement(key, skin) == nullptr);
        }
    }
    for (const auto &glyph : glyphs) {
        for (const char *source : {glyph.xbox, glyph.colored, glyph.white}) {
            assert(Replacement(source, Skin::Native) == nullptr);
            for (Skin skin : {Skin::Xbox, Skin::PSColored, Skin::PSWhite}) {
                const char *target = ForSkin(glyph, skin);
                const char *replacement = Replacement(source, skin);
                if (!strcmp(source, target)) assert(replacement == nullptr);
                else assert(replacement && !strcmp(replacement, target));
            }
        }
    }
}
