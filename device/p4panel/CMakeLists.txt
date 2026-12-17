# The 10.1 inch panel (T404): Elecrow's CrowPanel Advance 10.1 (ESP32-P4, 1024x600 MIPI-DSI, GT911 touch), a desk
# calculator for development. It runs the stand-in's calculator (firmware/standin.c's frame and keys) from this tree,
# so it is the firmware at this commit. Built in the pinned image with device/p4panel/build.sh. Only MIT parts of this
# repo and Espressif's Apache-2.0 components (NOTICE.md); no Elecrow code.
cmake_minimum_required(VERSION 3.16)
set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(stu32_p4panel)
