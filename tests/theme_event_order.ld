/* SPDX-License-Identifier: MIT */
/* ZMK dispatches .event_subscription entries in link order. Check the actual
 * firmware image, not the apparent order of parallel compiler invocations. */
ASSERT(zmk_event_sub_combozmk_position_state_changed < zmk_event_sub_keymapzmk_position_state_changed,
       "ZMK must process Space + Enter before emitting normal keycodes")
ASSERT(zmk_event_sub_activityzmk_position_state_changed < zmk_event_sub_sv_arrowszmk_position_state_changed,
       "Theme changes must count as keyboard activity")
ASSERT(zmk_event_sub_sv_arrowszmk_position_state_changed < zmk_event_sub_keymapzmk_position_state_changed,
       "Theme directions must be intercepted before the keymap")

#ifdef CONFIG_ZMK_RUNTIME_COMBO
ASSERT(zmk_event_sub_runtime_combozmk_position_state_changed < zmk_event_sub_keymapzmk_position_state_changed,
       "DYA combos must see physical events before ordinary key bindings")
#endif
