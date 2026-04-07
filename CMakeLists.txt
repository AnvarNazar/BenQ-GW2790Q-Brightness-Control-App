cmake_minimum_required(VERSION 4.1)
project(display_control_widget C)

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTK IMPORTED_TARGET gtk4)
pkg_check_modules(DDC IMPORTED_TARGET ddcutil)

set(CMAKE_C_STANDARD 23)

add_executable(dcw main.c)

target_link_libraries(dcw PRIVATE PkgConfig::GTK PkgConfig::DDC)
