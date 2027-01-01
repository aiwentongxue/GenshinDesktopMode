#pragma once
#include <cstdint>

// The iOS mouse path can set Mouse0 again while Mouse1 stays held. The
// desktop setter clears held but leaves a down+up pair. Unity's mouse getter
// reads held OR down, so even this contradictory pair fires another shot.
namespace DesktopPrimaryRelease {
constexpr unsigned key=323, word=key/32;
constexpr uint32_t bit=1u<<(key%32);

inline bool reconcile(bool wasPressed, uint32_t held, uint32_t &down, uint32_t &up) {
    // The AppKit queue delivers at most one edge per button in each update.
    // Preserve a real release on its first frame and discard only the echo.
    if ((held&bit) || !(down&up&bit)) return false;
    down&=~bit;
    if (!wasPressed) up&=~bit;
    return true;
}
}
