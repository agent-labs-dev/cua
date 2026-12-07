#pragma once

namespace cua::hyprland {

enum class PrimaryFocusAction { leave, forget, reuse };

// A compositor enter supersedes the synthetic enter on that client's resources.
inline PrimaryFocusAction primary_focus_action(bool user_owns_client, bool reuse_target) {
    if (user_owns_client) return PrimaryFocusAction::forget;
    return reuse_target ? PrimaryFocusAction::reuse : PrimaryFocusAction::leave;
}

}
