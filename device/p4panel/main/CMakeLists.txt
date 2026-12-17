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
if(NOT CMAKE_SCRIPT_MODE_FILE)
    set_source_files_properties("${CASIM}/casim.c" PROPERTIES COMPILE_OPTIONS "-Werror=frame-larger-than=1024"
                                OBJECT_DEPENDS "${CASIM}/.pin")
endif()

idf_component_register(
    SRCS p4panel_main.c ${CORE_SRCS} "${FW}/screen.c" "${FW}/tbook.c" "${FW}/font5x7.c" "${FW}/draw.c" "${FW}/app.c" "${FW}/apps.c"
         "${FW}/keymap.c" "${FW}/keys.c" "${FW}/power.c" "${FW}/store.c" "${FW}/ls027.c" "${FW}/settings.c" "${FW}/piezo.c" "${FW}/standin.c"
         "${FW}/help.c" "${FW}/help_text.c" ${GAMES_SRCS} "${CASIM}/casim.c"
    EMBED_FILES ${GAMES_EMBED}
    INCLUDE_DIRS . "${REPO}/core" "${FW}" "${REPO}/device" "${REPO}/build/games" "${CASIM}"
    REQUIRES esp_lcd esp_driver_i2c esp_driver_gpio esp_driver_uart esp_psram esp_partition spi_flash esp_timer esp_hw_support vfs)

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
# T404 step 1, a measurement only: -DP4_FRAME_WARN=1 turns the games' 1,024-byte frame guard into a warning, so the
# image links and its size can be read. On the P4, babal's bb_player_tick (player.c:378) takes a 1,328-byte frame and
# fails the guard, which the S3 passes; a product build (build.sh) keeps the guard and fails there until that is settled.
if(P4_FRAME_WARN)
    set_property(SOURCE ${GAMES_SRCS} APPEND PROPERTY COMPILE_OPTIONS "-Wno-error=frame-larger-than=")
endif()
