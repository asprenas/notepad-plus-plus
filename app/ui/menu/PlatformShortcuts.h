#pragma once

// Default shortcuts that differ by platform (docs/plan/phase-macos.md M2-02).
//
// On macOS Qt maps Ctrl to Cmd, so upstream Ctrl+<key> defaults become Cmd+<key>. These clash
// with system shortcuts that never reach the application or do something else:
//
//   upstream            macOS system use        macOS default here
//   Ctrl+H  Replace     Cmd+H  hide app         Cmd+Shift+H
//   Ctrl+M  Mark        Cmd+M  minimize         Cmd+Shift+M
//   Ctrl+Q  Block cmt   Cmd+Q  quit             Cmd+Option+/        (Cmd+/ is SCI_WORDPARTLEFT)
//   Ctrl+Shift+Q Stream Cmd+Shift+Q log out     Cmd+Option+Shift+/
//   Ctrl+Space  Auto-c. Cmd+Space Spotlight     Option+Esc   (Control+Space switches input source)
//   Ctrl+Alt+Space Path Cmd+Option+Space Finder Option+Shift+Esc
//   Ctrl+Tab  Next doc  Cmd+Tab app switcher    Control+Tab  (WindowCommands.cpp)
//   Alt+F4  Exit        Cmd+Q  quit (app menu)  Cmd+Q        (app menu item, QuitRole)
//   Preferences (none)  Cmd+,  preferences      Cmd+,        (app menu item, PreferencesRole)
//
// The shortcut values use the upstream virtual-key encoding of DefaultShortcuts.inc.

#include "menu/CommandIds.h"

#include <QtGlobal>

namespace npp::ui {

struct PlatformKeyOverride {
    int id, vk;
    bool ctrl, alt, shift;
};

inline const PlatformKeyOverride* platformKeyOverride([[maybe_unused]] int id)
{
#if defined(Q_OS_MACOS)
    static constexpr PlatformKeyOverride kMac[] = {
        {cmd::IDM_SEARCH_REPLACE, 0x48, true, false, true},          // Cmd+Shift+H
        {cmd::IDM_SEARCH_MARK, 0x4D, true, false, true},             // Cmd+Shift+M
        {cmd::IDM_EDIT_BLOCK_COMMENT, 0xBF, true, true, false},      // Cmd+Option+/
        {cmd::IDM_EDIT_STREAM_COMMENT, 0xBF, true, true, true},      // Cmd+Option+Shift+/
        {cmd::IDM_EDIT_AUTOCOMPLETE, 0x1B, false, true, false},      // Option+Esc
        {cmd::IDM_EDIT_AUTOCOMPLETE_PATH, 0x1B, false, true, true},  // Option+Shift+Esc
        {cmd::IDM_FILE_EXIT, 0x51, true, false, false},              // Cmd+Q
        {cmd::IDM_SETTING_PREFERENCE, 0xBC, true, false, false},     // Cmd+,
    };
    for (const auto& k : kMac)
        if (k.id == id)
            return &k;
#endif
    return nullptr;
}

// Applies platformKeyOverride() to a default-key record with vk/id/ctrl/alt/shift members.
template <typename DefKey>
void applyPlatformKeyOverride(DefKey& k)
{
    if (const PlatformKeyOverride* o = platformKeyOverride(k.id)) {
        k.vk = o->vk;
        k.ctrl = o->ctrl;
        k.alt = o->alt;
        k.shift = o->shift;
    }
}

} // namespace npp::ui
