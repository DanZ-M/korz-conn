if(CONFIG_KORZ_CONN)
  zephyr_library()
  zephyr_library_sources(src/conn_hunt.c src/conn_screen.c)
  zephyr_library_sources_ifdef(CONFIG_KORZ_CONN_BEHAVIOR src/behavior_conn.c)
  zephyr_include_directories(include)
  zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
  # config/conn_config.h (the user-editable settings) lives in the ZMK config dir
  zephyr_library_include_directories(${ZMK_CONFIG})

  # &bt BT_SEL n goes through zmk_ble_prof_select(); ZMK starts advertising with bt_le_adv_start().
  # Both are wrapped in src/conn_hunt.c: the first starts a hunt, the second lets the hunt
  # advertise faster. Without a hunt both calls go straight through, unchanged.
  zephyr_ld_options(-Wl,--wrap=zmk_ble_prof_select
                    -Wl,--wrap=bt_le_adv_start
                    -Wl,--wrap=bt_le_adv_stop)
endif()
