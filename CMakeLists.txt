zephyr_include_directories(include)
zephyr_library()
zephyr_library_include_directories("${APPLICATION_SOURCE_DIR}/include")
if(CONFIG_PANDAKB_DH06)
  zephyr_library_sources(src/dh06.c src/ui/render.c
    src/ui/assets/dh06_assets.c src/ui/assets/dh06_asset_decode.c
    src/ui/assets/dh06_fonts.c src/ui/assets/dh06_icons.c)
  if(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    zephyr_library_sources(src/ui/assets/dh06_bee_frames.c)
  else()
    zephyr_library_sources(src/ui/cat.c)
  endif()
  # Run the physical-position observer before behaviors can consume an event.
  target_sources(app PRIVATE src/status_screen.c)
endif()
if(CONFIG_ZMK_SPLIT_BLE AND (CONFIG_SHIELD_SILAKKA_VIEW_RIGHT OR CONFIG_PANDAKB_DH06))
  zephyr_library_sources(src/key_preview.c)
  # The Studio notification uses protobuf headers generated for the app target.
  target_sources(app PRIVATE src/key_preview_link.c)
endif()
if(CONFIG_PANDAKB_RGB_POWER)
  zephyr_library_sources(src/rgb_power.c)

  # Build the pinned upstream RGB engine with the Silakka power preference fix.
  # Apply the patch to a copy so the West checkout stays pristine.
  find_package(Git REQUIRED)
  set(rgb_source "${APPLICATION_SOURCE_DIR}/src/rgb_underglow.c")
  set(rgb_build_dir "${CMAKE_CURRENT_BINARY_DIR}/rgb")
  set(rgb_patch "${CMAKE_CURRENT_SOURCE_DIR}/patches/zmk-rgb-power-preference.patch")
  file(MAKE_DIRECTORY "${rgb_build_dir}")
  configure_file("${rgb_source}" "${rgb_build_dir}/rgb_underglow.c" COPYONLY)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${rgb_patch}")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env --unset=GIT_DIR --unset=GIT_WORK_TREE
            "GIT_CEILING_DIRECTORIES=${CMAKE_CURRENT_BINARY_DIR}"
            "${GIT_EXECUTABLE}" -c core.autocrlf=false apply --no-index --whitespace=nowarn "${rgb_patch}"
    WORKING_DIRECTORY "${rgb_build_dir}"
    COMMAND_ERROR_IS_FATAL ANY
  )
  set_property(SOURCE "${rgb_source}" TARGET_DIRECTORY app PROPERTY HEADER_FILE_ONLY TRUE)
  target_sources(app PRIVATE "${rgb_build_dir}/rgb_underglow.c")
endif()
zephyr_library_sources_ifdef(CONFIG_INPUT_TPS43 drivers/tps43/tps43.c)
target_sources_ifdef(CONFIG_INPUT_TPS43 app PRIVATE drivers/tps43/tps43_idle_sleeper.c)
if(CONFIG_SHIELD_SILAKKA_VIEW_LEFT OR CONFIG_SHIELD_SILAKKA_VIEW_RIGHT)
  zephyr_library_sources(tests/firmware_contract.c)
endif()
if(CONFIG_PANDAKB_DH06 AND CONFIG_ZMK_SLEEP)
  message(FATAL_ERROR "Color View requires serial VCOM maintenance; keep ZMK_SLEEP=n")
endif()
