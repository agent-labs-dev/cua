#pragma once

namespace cua::hyprland {

enum class PrimaryFocusAction { leave, forget, reuse };

// The compositor may have cleared or replaced the synthetic enter already.
inline PrimaryFocusAction primary_focus_action(bool compositor_replaced_focus, bool reuse_target) {
    if (compositor_replaced_focus) return PrimaryFocusAction::forget;
    return reuse_target ? PrimaryFocusAction::reuse : PrimaryFocusAction::leave;
}

}
