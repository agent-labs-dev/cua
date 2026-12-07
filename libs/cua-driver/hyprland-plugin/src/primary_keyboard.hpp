#pragma once

#include <xkbcommon/xkbcommon-names.h>
#include <xkbcommon/xkbcommon.h>

#include <array>
#include <cstdint>
#include <optional>
#include <utility>

namespace cua::hyprland {

// Translate the agent's US key symbol into the client's physical keymap.
inline std::optional<std::pair<std::uint32_t, xkb_mod_mask_t>> primary_translate(
    xkb_keymap* physical_keymap, xkb_state* keyboard_state, std::uint32_t code) {
    if (!physical_keymap || !keyboard_state) return std::nullopt;
    const auto wanted = xkb_state_key_get_one_sym(keyboard_state, code + 8);
    if (wanted == XKB_KEY_NoSymbol) return std::nullopt;
    const auto max = xkb_keymap_max_keycode(physical_keymap);
    for (xkb_keycode_t kc = xkb_keymap_min_keycode(physical_keymap); kc <= max; ++kc) {
        const auto levels = xkb_keymap_num_levels_for_key(physical_keymap, kc, 0);
        for (xkb_level_index_t level = 0; level < levels; ++level) {
            const xkb_keysym_t* syms = nullptr;
            if (xkb_keymap_key_get_syms_by_level(physical_keymap, kc, 0, level, &syms) != 1 || syms[0] != wanted) continue;
            xkb_mod_mask_t masks[4] = {};
            if (level > 0 && xkb_keymap_key_get_mods_for_level(physical_keymap, kc, 0, level, masks, 4) < 1) continue;
            return std::pair{kc - 8, level > 0 ? masks[0] : xkb_mod_mask_t{0}};
        }
    }
    return std::nullopt;
}

inline xkb_mod_mask_t primary_chord_mods(xkb_keymap* physical_keymap, xkb_state* keyboard_state,
                                    std::optional<std::uint32_t> translated_code = std::nullopt) {
    xkb_mod_mask_t mask = 0;
    if (!physical_keymap || !keyboard_state) return mask;
    for (const char* name : {XKB_MOD_NAME_CTRL, XKB_MOD_NAME_ALT, XKB_MOD_NAME_LOGO}) {
        if (xkb_state_mod_name_is_active(keyboard_state, name, XKB_STATE_MODS_EFFECTIVE) <= 0) continue;
        const auto index = xkb_keymap_mod_get_index(physical_keymap, name);
        if (index != XKB_MOD_INVALID) mask |= xkb_mod_mask_t{1} << index;
    }
    const auto agent_shift = xkb_keymap_mod_get_index(xkb_state_get_keymap(keyboard_state), XKB_MOD_NAME_SHIFT);
    const auto physical_shift = xkb_keymap_mod_get_index(physical_keymap, XKB_MOD_NAME_SHIFT);
    // A Shift used to select a symbol is already represented by the translated key's level.
    // A Shift held for a shortcut, such as Shift+F1, must still reach the client.
    if (agent_shift != XKB_MOD_INVALID && physical_shift != XKB_MOD_INVALID &&
        xkb_state_mod_index_is_active(keyboard_state, agent_shift, XKB_STATE_MODS_EFFECTIVE) > 0 &&
        (!translated_code ||
         xkb_state_mod_index_is_consumed2(keyboard_state, *translated_code + 8, agent_shift, XKB_CONSUMED_MODE_GTK) <= 0))
        mask |= xkb_mod_mask_t{1} << physical_shift;
    return mask;
}

template <typename SendKey>
bool send_agent_key_chord(std::uint32_t code, std::uint32_t mods, SendKey send_key) {
    const std::array<std::uint32_t, 4> modifiers{42, 29, 56, 125};
    for (unsigned i = 0; i < modifiers.size(); ++i)
        if ((mods & (1u << i)) && modifiers[i] != code) send_key(modifiers[i], true);
    const bool delivered = send_key(code, true);
    send_key(code, false);
    for (int i = modifiers.size() - 1; i >= 0; --i)
        if ((mods & (1u << i)) && modifiers[i] != code) send_key(modifiers[i], false);
    return delivered;
}

}
