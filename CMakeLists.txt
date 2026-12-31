# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.22)
project(asciiwm-plasma VERSION 1.0.0 LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(ID io.github.dmitthedazed.asciiwm)

include(CTest)
include(GNUInstallDirs)
find_package(PkgConfig REQUIRED)
find_package(Qt6 6.5 REQUIRED COMPONENTS DBus Quick ShaderTools)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
find_program(MSGFMT msgfmt REQUIRED)

set(WALLPAPER ${CMAKE_INSTALL_DATADIR}/plasma/wallpapers/${ID})
set(NATIVE ${WALLPAPER}/contents/ui/native)

# The scenes. Each picture is drawn by a process of its own.
# On x86-64 there is a second build for processors with AVX2; the plugin picks the one that runs.
set(RENDERERS asciiwm-renderer)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    list(APPEND RENDERERS asciiwm-renderer-v3)
endif()
foreach(renderer ${RENDERERS})
    add_executable(${renderer} renderer/renderer.c)
    target_compile_options(${renderer} PRIVATE -O3 -ffast-math -fno-math-errno -Wall -Wno-unused)
    target_link_options(${renderer} PRIVATE -ffast-math)
    target_link_libraries(${renderer} PRIVATE PkgConfig::CAIRO m)
endforeach()
if(TARGET asciiwm-renderer-v3)
    target_compile_options(asciiwm-renderer-v3 PRIVATE -march=x86-64-v3)
endif()

# The QML module that runs them and hands the characters to the GPU.
add_library(asciiwmscenes MODULE
    plugin/engine.cpp
    plugin/kwinpointer.cpp
    plugin/plugin.cpp
    plugin/plugin.qrc
    plugin/scene.cpp
)
set_target_properties(asciiwmscenes PROPERTIES AUTOMOC ON AUTORCC ON CXX_VISIBILITY_PRESET hidden)
target_compile_features(asciiwmscenes PRIVATE cxx_std_20)
target_compile_options(asciiwmscenes PRIVATE -Wall -Wextra)
target_link_libraries(asciiwmscenes PRIVATE Qt6::DBus Qt6::Quick)

add_custom_command(
    OUTPUT cells.frag.qsb
    COMMAND Qt6::qsb --glsl "100 es,120,150" --hlsl 50 --msl 12 -o cells.frag.qsb ${CMAKE_CURRENT_SOURCE_DIR}/plugin/cells.frag
    DEPENDS plugin/cells.frag
    VERBATIM
)
add_custom_target(shader ALL DEPENDS cells.frag.qsb)

file(GLOB translations CONFIGURE_DEPENDS po/*.po)
foreach(po ${translations})
    get_filename_component(language ${po} NAME_WE)
    add_custom_command(OUTPUT ${language}.mo COMMAND ${MSGFMT} -o ${language}.mo ${po} DEPENDS ${po} VERBATIM)
    list(APPEND catalogs ${language}.mo)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${language}.mo
        DESTINATION ${CMAKE_INSTALL_LOCALEDIR}/${language}/LC_MESSAGES RENAME plasma_wallpaper_${ID}.mo)
endforeach()
add_custom_target(translations ALL DEPENDS ${catalogs})

install(DIRECTORY package/ DESTINATION ${WALLPAPER})
install(FILES LICENSE NOTICE DESTINATION ${WALLPAPER})
install(FILES plugin/qmldir ${CMAKE_CURRENT_BINARY_DIR}/cells.frag.qsb DESTINATION ${NATIVE})
install(TARGETS ${RENDERERS} RUNTIME DESTINATION ${NATIVE})
install(TARGETS asciiwmscenes LIBRARY DESTINATION ${NATIVE})

add_custom_target(uninstall
    COMMAND ${CMAKE_COMMAND} -DMANIFEST=${CMAKE_CURRENT_BINARY_DIR}/install_manifest.txt -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/uninstall.cmake
    VERBATIM)

if(BUILD_TESTING)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    foreach(renderer ${RENDERERS})
        add_test(NAME ${renderer} COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tests/scenes.py $<TARGET_FILE:${renderer}>)
        set_tests_properties(${renderer} PROPERTIES SKIP_RETURN_CODE 77)
    endforeach()
endif()
