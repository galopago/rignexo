cmake_minimum_required(VERSION 3.20)

if(NOT DEFINED TINYUSB_ROOT)
  if(DEFINED ENV{TINYUSB_ROOT})
    set(TINYUSB_ROOT "$ENV{TINYUSB_ROOT}")
  else()
    set(TINYUSB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/external/tinyusb")
  endif()
endif()

if(NOT EXISTS "${TINYUSB_ROOT}/hw/bsp/family_support.cmake")
  message(FATAL_ERROR "TinyUSB not found at TINYUSB_ROOT=${TINYUSB_ROOT}. Run ./scripts/build.sh")
endif()

include(${TINYUSB_ROOT}/hw/bsp/family_support.cmake)

# Artefact basename: rignexo-rp2350 / rignexo-rp2040 (uf2, elf, bin, hex, map).
if(NOT DEFINED CHIP)
  if(DEFINED PICO_BOARD AND PICO_BOARD MATCHES "rp2040")
    set(CHIP rp2040)
  else()
    set(CHIP rp2350)
  endif()
endif()
if(NOT CHIP STREQUAL "rp2350" AND NOT CHIP STREQUAL "rp2040")
  message(FATAL_ERROR "CHIP=${CHIP} (expected rp2350 or rp2040)")
endif()
set(PROJECT_NAME "rignexo-${CHIP}")
project(${PROJECT_NAME} C CXX ASM)

family_initialize_project(${PROJECT_NAME} ${CMAKE_CURRENT_LIST_DIR})

if(FAMILY STREQUAL "espressif")
  return()
endif()

add_executable(${PROJECT_NAME})

pico_generate_pio_header(${PROJECT_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/src/mode_led.pio)

target_sources(${PROJECT_NAME} PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/mode4_tnc.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/src/afsk.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/src/hdlc_tx.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/src/kiss.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/opentnc/demod.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/opentnc/biquad.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/opentnc/dpll.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/opentnc/peak.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/opentnc/hdlc.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/shim/globals.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/shim/board_demod.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/shim/ax25buffer.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/shim/layer2.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc/shim/sinetable.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/audio_adc.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/audio_pwm.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/cat_kenwood.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/cdc_app.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/cdc_line_state.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/main.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode_led_pio.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode_store.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/ptt.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/uac2_app.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/usb_descriptors.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/vox.c
  # D87 §6 retired from the device link (files stay in git):
  # afsk_bell202.c kiss_cdc.c hdlc_ax25.c bitcap.c opentnc_rx/*
  # aprs_rx/** (only callers were those retired TUs; Modes 1–3 do not reference them)
  # direwolf_afsk/** and pico_tnc_rx/** + afsk_aplus/** stay unlinked
)

set(MODE4_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc)
set(MODE4_SOURCES
  ${MODE4_DIR}/mode4_tnc.c
  ${MODE4_DIR}/src/afsk.c
  ${MODE4_DIR}/src/hdlc_tx.c
  ${MODE4_DIR}/src/kiss.c
  ${MODE4_DIR}/opentnc/demod.c
  ${MODE4_DIR}/opentnc/biquad.c
  ${MODE4_DIR}/opentnc/dpll.c
  ${MODE4_DIR}/opentnc/peak.c
  ${MODE4_DIR}/opentnc/hdlc.c
  ${MODE4_DIR}/shim/globals.c
  ${MODE4_DIR}/shim/board_demod.c
  ${MODE4_DIR}/shim/ax25buffer.c
  ${MODE4_DIR}/shim/layer2.c
  ${MODE4_DIR}/shim/sinetable.c
)
set_source_files_properties(${MODE4_SOURCES} PROPERTIES
  COMPILE_DEFINITIONS "CONFIG_FPU=1"
)
set_property(SOURCE ${MODE4_SOURCES} APPEND PROPERTY INCLUDE_DIRECTORIES
  ${MODE4_DIR}/include
  ${MODE4_DIR}/opentnc
  ${MODE4_DIR}/shim
)

target_include_directories(${PROJECT_NAME} PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${CMAKE_CURRENT_SOURCE_DIR}/src/mode4_tnc
)

family_configure_device_example(${PROJECT_NAME} noos)

target_link_libraries(${PROJECT_NAME} PRIVATE
  hardware_pwm
  hardware_adc
  hardware_dma
  hardware_gpio
  hardware_timer
  hardware_clocks
  hardware_pio
  hardware_flash
  pico_multicore
  m
)
