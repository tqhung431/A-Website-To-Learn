if(CONFIG_ELAB_QEMU_IDLE)
  zephyr_library()
  zephyr_library_sources(qemu_idle.c)
endif()
