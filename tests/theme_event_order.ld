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

ASSERT(zmk_event_sub_activityzmk_position_state_changed < zmk_event_sub_sv_factoryzmk_position_state_changed,
       "Factory contact tests must count as activity")
ASSERT(zmk_event_sub_sv_factoryzmk_position_state_changed < zmk_event_sub_combozmk_position_state_changed,
       "Tested keys must not run commands")
ASSERT(zmk_event_sub_combozmk_position_state_changed < zmk_event_sub_sv_arrowszmk_position_state_changed,
       "Resolve the four-key combo before an overlapping theme arrow")
ASSERT(zmk_event_sub_activityzmk_sensor_event < zmk_event_sub_sv_factoryzmk_sensor_event,
       "Factory rotation must count as activity")
ASSERT(zmk_event_sub_sv_factoryzmk_sensor_event < zmk_event_sub_keymapzmk_sensor_event,
       "Testing rotation must not change volume")
#ifdef CONFIG_ZMK_RUNTIME_COMBO
ASSERT(zmk_event_sub_sv_factoryzmk_position_state_changed < zmk_event_sub_runtime_combozmk_position_state_changed,
       "Factory keys must not activate DYA combos")
#endif
