cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(pico_btkm_selector C CXX ASM)

pico_sdk_init()

set(PICO_PIO_USB_PATH "" CACHE PATH "Path to Pico-PIO-USB 0.7.3")
if (NOT PICO_PIO_USB_PATH)
    message(FATAL_ERROR "Set PICO_PIO_USB_PATH to Pico-PIO-USB 0.7.3")
endif()
add_subdirectory(${PICO_PIO_USB_PATH} pico_pio_usb)

add_executable(btkm_firmware
    src/ble_hid.c
    src/board.c
    src/buttons.c
    src/hid_parser.c
    src/hid_router.c
    src/leds.c
    src/main.c
    src/mode.c
    src/settings.c
    src/usb_device.c
    src/usb_host.c
)

target_include_directories(btkm_firmware PRIVATE src)

target_sources(btkm_firmware PRIVATE
    ${PICO_TINYUSB_PATH}/src/portable/raspberrypi/pio_usb/hcd_pio_usb.c
)

target_compile_definitions(btkm_firmware PRIVATE
    PIO_USB_USE_TINYUSB=1
)

target_link_libraries(btkm_firmware PRIVATE
    pico_stdlib
    pico_cyw43_arch_none
    pico_btstack_cyw43
    pico_btstack_ble
    pico_btstack_flash_bank
    pico_pio_usb
    tinyusb_device
    tinyusb_host
    hardware_flash
    hardware_watchdog
)

pico_btstack_make_gatt_header(btkm_firmware PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/src/btkm_hid.gatt
)

pico_add_extra_outputs(btkm_firmware)
