zephyr_include_directories(include)
zephyr_library()
zephyr_library_include_directories("${APPLICATION_SOURCE_DIR}/include")
if(CONFIG_PANDAKB_DH06)
  if(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    set(sv_side right)
  else()
    set(sv_side left)
  endif()
  set(packer "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pack_animation.py")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${packer}")
  foreach(theme panda orbit analog eyes quest rally)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                 "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/assets/${theme}_${sv_side}.inc")
  endforeach()
  execute_process(COMMAND "${PYTHON_EXECUTABLE}" "${packer}" "${sv_side}"
                          "${CMAKE_CURRENT_BINARY_DIR}/sv_animation.inc"
                  COMMAND_ERROR_IS_FATAL ANY)
  zephyr_library_include_directories("${CMAKE_CURRENT_BINARY_DIR}")
  zephyr_library_sources(src/dh06.c src/ui/factory.c src/ui/render.c src/ui/assets/dh06_fonts.c)
  target_sources(app PRIVATE src/status_screen.c)
endif()

# Patch copies of pinned ZMK sources so the West checkout stays pristine.
function(sv_patch_zmk_source filename patch_name)
  find_package(Git REQUIRED)
  set(upstream "${APPLICATION_SOURCE_DIR}/src/${filename}")
  set(patched_dir "${CMAKE_CURRENT_BINARY_DIR}/patched-zmk")
  set(patched "${patched_dir}/${filename}")
  set(patch "${CMAKE_CURRENT_SOURCE_DIR}/patches/${patch_name}")
  get_filename_component(patched_parent "${patched}" DIRECTORY)
  file(MAKE_DIRECTORY "${patched_parent}")
  configure_file("${upstream}" "${patched}" COPYONLY)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${patch}")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env --unset=GIT_DIR --unset=GIT_WORK_TREE
            "GIT_CEILING_DIRECTORIES=${CMAKE_CURRENT_BINARY_DIR}"
            "${GIT_EXECUTABLE}" -c core.autocrlf=false apply --no-index --whitespace=nowarn "${patch}"
    WORKING_DIRECTORY "${patched_dir}"
    COMMAND_ERROR_IS_FATAL ANY
  )
  set_property(SOURCE "${upstream}" TARGET_DIRECTORY app PROPERTY HEADER_FILE_ONLY TRUE)
  target_sources(app PRIVATE "${patched}")
endfunction()

if(CONFIG_ZMK_SPLIT_BLE)
  # Use the pinned split transport without replacing either BLE source file.
  target_sources(app PRIVATE src/split_status.c)
endif()

# Only the right central chooses the HID transport. Do not patch reset or
# move the split Bluetooth sources in the application's initialization order.
if(CONFIG_SHIELD_SILAKKA_VIEW_RIGHT AND CONFIG_ZMK_SPLIT_ROLE_CENTRAL AND CONFIG_ZMK_USB)
  sv_patch_zmk_source(endpoints.c zmk-usb-priority.patch)
endif()

if(CONFIG_PANDAKB_RGB_POWER)
  zephyr_library_sources(src/rgb_power.c)
  sv_patch_zmk_source(rgb_underglow.c zmk-rgb-power-preference.patch)
endif()
zephyr_library_sources_ifdef(CONFIG_INPUT_TPS43 drivers/tps43/tps43.c)
target_sources_ifdef(CONFIG_INPUT_TPS43 app PRIVATE drivers/tps43/tps43_idle_sleeper.c)
if(CONFIG_SHIELD_SILAKKA_VIEW_LEFT OR CONFIG_SHIELD_SILAKKA_VIEW_RIGHT)
  zephyr_library_sources(tests/firmware_contract.c)
  if(CONFIG_ZMK_SLEEP)
    zephyr_library_sources(src/sv_power.c)
    sv_patch_zmk_source(activity.c zmk-activity-deep-sleep.patch)
  endif()
endif()

# Leave the BLE sources in ZMK's own initialization order. Test mode
# intercepts physical events after activity and before any key behaviors.
if(CONFIG_ZMK_SPLIT_BLE)
  target_sources(app PRIVATE src/factory.c)
  if(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    # The 4-key test overlaps Space+Enter. Native combo.c can replay the
    # first arrow from *after* its own listener. Put the filter after it.
    set(stock_combo "${APPLICATION_SOURCE_DIR}/src/combo.c")
    set(ordered_combo "${CMAKE_CURRENT_BINARY_DIR}/ordered-combo.c")
    configure_file("${stock_combo}" "${ordered_combo}" COPYONLY)
    set_property(SOURCE "${stock_combo}" TARGET_DIRECTORY app PROPERTY HEADER_FILE_ONLY TRUE)
    target_sources(app PRIVATE "${ordered_combo}")
  endif()
  target_sources(app PRIVATE src/theme.c)
  if(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    zephyr_linker_sources(SECTIONS tests/theme_event_order.ld)
  endif()
endif()
