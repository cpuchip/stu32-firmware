# The core and the portable firmware (with firmware/standin.c's frame and keys), linked with the decimal library
# cross-built for the P4 (scripts/fetch-intel-dfp.sh with TARGET=esp32p4, run by device/p4panel/build.sh)
get_filename_component(REPO "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(BID_LIB "${REPO}/build/intel-esp32p4/libbid.a")
set(BID_INC "${REPO}/third_party/intel-dfp/esp32p4/IntelRDFPMathLib20U5/LIBRARY/src")
if(CMAKE_SCRIPT_MODE_FILE)
    file(GLOB CORE_SRCS "${REPO}/core/*.c")
else()
    file(GLOB CORE_SRCS CONFIGURE_DEPENDS "${REPO}/core/*.c")
endif()
set(FW "${REPO}/firmware")
if(NOT EXISTS "${REPO}/build/games/games.cmake")
    message(FATAL_ERROR "no ${REPO}/build/games/games.cmake: run python3 scripts/gen_games.py games.list build/games")
endif()
include("${REPO}/build/games/games.cmake")
set(CASIM "${REPO}/build/casim")
if(NOT EXISTS "${CASIM}/.pin" OR NOT EXISTS "${CASIM}/casim_pin.h")
    message(FATAL_ERROR "no ${CASIM}: run scripts/fetch-casim.sh")
endif()
# -Wno-error=maybe-uninitialized, casim.c on the P4 only (T404): its riscv gcc 14.2 calls tw_read's t and q (Casimir
# 1.23.0 on; casim.c:16955 at c990569) maybe uninitialized at the K_POW loop. Read as a false positive (abacus #25791):
# the loop runs only when ok && m > 0, and that path has set both or left the switch. Still printed, not an error.
if(NOT CMAKE_SCRIPT_MODE_FILE)
    set_source_files_properties("${CASIM}/casim.c" PROPERTIES COMPILE_OPTIONS "-Werror=frame-larger-than=1024;-Wno-error=maybe-uninitialized"
                                OBJECT_DEPENDS "${CASIM}/.pin")
endif()

idf_component_register(
    SRCS p4panel_main.c ${CORE_SRCS} "${FW}/screen.c" "${FW}/tbook.c" "${FW}/font5x7.c" "${FW}/draw.c" "${FW}/app.c" "${FW}/apps.c"
         "${FW}/keymap.c" "${FW}/keys.c" "${FW}/power.c" "${FW}/store.c" "${FW}/ls027.c" "${FW}/settings.c" "${FW}/piezo.c" "${FW}/standin.c" "${FW}/portrait.c"
         "${FW}/help.c" "${FW}/help_text.c" ${GAMES_SRCS} "${CASIM}/casim.c"
    EMBED_FILES ${GAMES_EMBED}
    INCLUDE_DIRS . "${REPO}/core" "${FW}" "${REPO}/device" "${REPO}/build/games" "${CASIM}"
    REQUIRES esp_lcd esp_driver_i2c esp_driver_gpio esp_driver_uart nvs_flash esp_psram esp_partition spi_flash esp_timer esp_hw_support vfs)

if(NOT EXISTS "${BID_LIB}")
    message(FATAL_ERROR "no ${BID_LIB}: run TARGET=esp32p4 scripts/fetch-intel-dfp.sh")
endif()
target_include_directories(${COMPONENT_LIB} SYSTEM PRIVATE "${BID_INC}")
set(AB_COMMIT_H "${CMAKE_CURRENT_BINARY_DIR}/ab_commit.h")
add_custom_target(ab_commit ALL
    COMMAND ${CMAKE_COMMAND} -DREPO=${REPO} -DOUT=${AB_COMMIT_H} -P ${REPO}/scripts/gen_commit.cmake
    BYPRODUCTS ${AB_COMMIT_H} VERBATIM)
add_dependencies(${COMPONENT_LIB} ab_commit)
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(${COMPONENT_LIB} PRIVATE AB_HAVE_COMMIT_H=1 AB_CASIM=1)
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    DECIMAL_CALL_BY_REFERENCE=0 DECIMAL_GLOBAL_ROUNDING=0 DECIMAL_GLOBAL_EXCEPTION_FLAGS=0)
target_link_libraries(${COMPONENT_LIB} PRIVATE "${BID_LIB}")
set_source_files_properties("${REPO}/core/arena.c" PROPERTIES COMPILE_OPTIONS "-include;${REPO}/device/pool_attr.h")
set_source_files_properties("${FW}/tbook.c" PROPERTIES COMPILE_OPTIONS "-include;${REPO}/device/pool_attr.h")
# abacus #25048 ruling 1: babal's bb_player_tick (player.c:361) takes a 1,328-byte frame on the P4 (the guard's figure;
# -fstack-usage says 1,392), over the games' 1,024-byte guard, which is the S3's stack budget and which the S3 passes.
# On this panel only, player.c's limit is that measured 1,328, still an error: the function may not grow, and the
# file's next largest frame is 112 bytes. Every other file in the games and Casimir keeps 1,024. The calc task's stack
# carries the difference (p4panel_main.c CALC_STACK).
set(P4_PLAYER "${REPO}/build/games/babal/games/babal/core/player.c")
if(NOT P4_PLAYER IN_LIST GAMES_SRCS)
    message(FATAL_ERROR "babal's player.c is not where the frame exception names it: ${P4_PLAYER}")
endif()
set_property(SOURCE "${P4_PLAYER}" APPEND PROPERTY COMPILE_OPTIONS "-Werror=frame-larger-than=1328")

# T404, the flicker: Michael's "Yes, try both". ON builds the test image with the timing this panel ran on under its
# old build (51 MHz, hsync pulse 70, vsync pulse 10); OFF (the default) is Espressif's EK79007 timing (A315).
option(P4PANEL_PANEL_TIMING "the panel's own timing, the flicker test build" OFF)
if(P4PANEL_PANEL_TIMING)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE P4PANEL_PANEL_TIMING=1)
endif()
