cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(zephyr_devicetree)

# The same (given) main.c as the lab directory: only the configuration differs.
target_sources(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src/main.c)
target_include_directories(app PRIVATE ${LAB_COMMON})
