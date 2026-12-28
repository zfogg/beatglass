#pragma once

namespace beatglass::desktop {
/** Escape-control window visibility state used to gate click-through safety across all OSes. */
enum class OverlayControlState { unavailable, hidden, minimized, visible };

/** Click-through is permitted only when a distinct control window is visible and not minimized. */
inline constexpr bool can_enable_click_through(bool has_overlay,
                                               bool same_window,
                                               OverlayControlState control_state) noexcept {
  return has_overlay && !same_window && control_state == OverlayControlState::visible;
}

/** Interactive dragging is permitted only while the overlay is visible and not click-through. */
inline constexpr bool can_begin_overlay_drag(bool has_overlay,
                                             bool overlay_visible,
                                             bool click_through) noexcept {
  return has_overlay && overlay_visible && !click_through;
}
} // namespace beatglass::desktop
