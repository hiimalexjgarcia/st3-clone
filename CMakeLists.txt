cmake_minimum_required(VERSION 3.16)
project(st3_clone C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(_sdl2_raw_inc "")
set(ST3_SDL2_LINK "")
set(ST3_SDL2_LIB_DIRS "")

find_package(SDL2 CONFIG QUIET)
if(SDL2_FOUND AND TARGET SDL2::SDL2)
    get_target_property(_sdl2_target_inc SDL2::SDL2 INTERFACE_INCLUDE_DIRECTORIES)
    if(_sdl2_target_inc)
        set(_sdl2_raw_inc ${_sdl2_target_inc})
    elseif(DEFINED SDL2_INCLUDE_DIRS)
        set(_sdl2_raw_inc ${SDL2_INCLUDE_DIRS})
    endif()
    set(ST3_SDL2_LINK SDL2::SDL2)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    set(_sdl2_raw_inc ${SDL2_INCLUDE_DIRS})
    set(ST3_SDL2_LINK ${SDL2_LIBRARIES})
    set(ST3_SDL2_LIB_DIRS ${SDL2_LIBRARY_DIRS})
endif()

set(ST3_SDL2_INCLUDES "")
foreach(_inc IN LISTS _sdl2_raw_inc)
    if(_inc MATCHES "^\\$<")
        continue()
    endif()
    list(APPEND ST3_SDL2_INCLUDES "${_inc}")
    get_filename_component(_base "${_inc}" NAME)
    if(_base STREQUAL "SDL2")
        get_filename_component(_parent "${_inc}" DIRECTORY)
        list(APPEND ST3_SDL2_INCLUDES "${_parent}")
    endif()
endforeach()
list(REMOVE_DUPLICATES ST3_SDL2_INCLUDES)

set(ST3_MATH_LIB "")
if(UNIX)
    set(ST3_MATH_LIB m)
endif()

if(MSVC)
    set(ST3_WARN_FLAGS /W3 /D_CRT_SECURE_NO_WARNINGS)
else()
    set(ST3_WARN_FLAGS -Wall -Wextra -Wpedantic)
endif()

add_library(st3play STATIC
    third_party/st3play/dig.c
    third_party/st3play/digadl.c
    third_party/st3play/digamg.c
    third_party/st3play/digcmd.c
    third_party/st3play/digdata.c
    third_party/st3play/dig_gus.c
    third_party/st3play/digread.c
    third_party/st3play/load.c
    third_party/st3play/mixer/gus_gf1.c
    third_party/st3play/mixer/sbpro.c
    third_party/st3play/mixer/sinc.c
    third_party/st3play/opl2/opl2.c
)

target_include_directories(st3play PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/st3play
)

if(MSVC)
    target_compile_options(st3play PRIVATE
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/src/engine/st3_mixer_hooks.h"
        /W2 /D_CRT_SECURE_NO_WARNINGS
    )
else()
    target_compile_options(st3play PRIVATE
        "SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/src/engine/st3_mixer_hooks.h\""
        -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare
    )
endif()

add_library(st3_doc STATIC
    src/engine/st3_doc.c
    src/engine/st3_doc_ins.c
)

target_include_directories(st3_doc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(st3_doc PRIVATE ${ST3_WARN_FLAGS})

set(ST3_UI_STATE_SOURCES
    src/app/ui_state.c
    src/app/ui_block.c
    src/app/ui_browser.c
    src/app/ui_config.c
)

set(ST3_UI_RENDER_SOURCES
    src/app/ui_render.c
    src/app/ui_render_edit.c
    src/app/ui_render_ins.c
    src/app/ui_render_info.c
    src/app/ui_render_sys.c
)

set(ST3_UI_INPUT_SOURCES
    src/app/ui_input.c
    src/app/ui_input_modals.c
    src/app/ui_input_pattern.c
    src/app/ui_input_orders.c
    src/app/ui_input_instruments.c
    src/app/ui_input_views.c
)

set(ST3_ENGINE_SOURCES
    src/engine/st3_engine.c
    src/engine/st3_audio_sdl.c
)

add_executable(st3-clone
    src/app/main.c
    src/app/ui_grid.c
    ${ST3_UI_STATE_SOURCES}
    ${ST3_UI_RENDER_SOURCES}
    ${ST3_UI_INPUT_SOURCES}
    ${ST3_ENGINE_SOURCES}
)

target_include_directories(st3-clone PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/st3play
    ${ST3_SDL2_INCLUDES}
)
target_compile_options(st3-clone PRIVATE ${ST3_WARN_FLAGS})
if(WIN32)
    target_compile_definitions(st3-clone PRIVATE SDL_MAIN_HANDLED)
endif()
if(ST3_SDL2_LIB_DIRS)
    target_link_directories(st3-clone PRIVATE ${ST3_SDL2_LIB_DIRS})
endif()
target_link_libraries(st3-clone PRIVATE
    st3play
    st3_doc
    ${ST3_SDL2_LINK}
    ${ST3_MATH_LIB}
)

add_executable(test_doc tests/test_doc.c)
target_link_libraries(test_doc PRIVATE st3_doc)
target_compile_options(test_doc PRIVATE ${ST3_WARN_FLAGS})

add_executable(test_doc_roundtrip tests/test_doc_roundtrip.c)
target_link_libraries(test_doc_roundtrip PRIVATE st3_doc)
target_compile_options(test_doc_roundtrip PRIVATE ${ST3_WARN_FLAGS})

add_executable(fuzz_doc tests/fuzz_doc.c)
target_link_libraries(fuzz_doc PRIVATE st3_doc)
target_compile_options(fuzz_doc PRIVATE ${ST3_WARN_FLAGS})

add_executable(test_ui
    tests/test_ui.c
    ${ST3_UI_STATE_SOURCES}
)
target_include_directories(test_ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${ST3_SDL2_INCLUDES}
)
target_link_libraries(test_ui PRIVATE st3_doc)
target_compile_options(test_ui PRIVATE ${ST3_WARN_FLAGS})

add_executable(test_ui_input
    tests/test_ui_input.c
    ${ST3_UI_INPUT_SOURCES}
    ${ST3_UI_STATE_SOURCES}
)
target_include_directories(test_ui_input PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${ST3_SDL2_INCLUDES}
)
if(WIN32)
    target_compile_definitions(test_ui_input PRIVATE SDL_MAIN_HANDLED)
endif()
target_link_libraries(test_ui_input PRIVATE st3_doc)
target_compile_options(test_ui_input PRIVATE ${ST3_WARN_FLAGS})

add_executable(test_engine
    tests/test_engine.c
    ${ST3_ENGINE_SOURCES}
)
target_include_directories(test_engine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/st3play
    ${ST3_SDL2_INCLUDES}
)
if(WIN32)
    target_compile_definitions(test_engine PRIVATE SDL_MAIN_HANDLED)
endif()
if(ST3_SDL2_LIB_DIRS)
    target_link_directories(test_engine PRIVATE ${ST3_SDL2_LIB_DIRS})
endif()
target_link_libraries(test_engine PRIVATE
    st3play
    st3_doc
    ${ST3_SDL2_LINK}
    ${ST3_MATH_LIB}
)
target_compile_options(test_engine PRIVATE ${ST3_WARN_FLAGS})

option(ST3_SANITIZE "Enable ASan+UBSan" OFF)

if(ST3_SANITIZE AND NOT MSVC)
    foreach(_tgt st3play st3_doc st3-clone test_doc test_doc_roundtrip fuzz_doc test_ui test_ui_input test_engine)
        target_compile_options(${_tgt} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${_tgt} PRIVATE -fsanitize=address,undefined)
    endforeach()
endif()

enable_testing()
add_test(NAME smoke_render
    COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke_render.sh $<TARGET_FILE:st3-clone>)
add_test(NAME doc_unit
    COMMAND $<TARGET_FILE:test_doc>)
add_test(NAME doc_unit_roundtrip
    COMMAND $<TARGET_FILE:test_doc_roundtrip>
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/note.s3m
            ${CMAKE_CURRENT_BINARY_DIR}/test_doc_roundtrip_out.s3m)
add_test(NAME fuzz_doc_smoke
    COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_fuzz_smoke.sh $<TARGET_FILE:fuzz_doc>)
add_test(NAME engine_unit
    COMMAND $<TARGET_FILE:test_engine> ${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/note.s3m)
add_test(NAME ui_unit
    COMMAND $<TARGET_FILE:test_ui>)
add_test(NAME ui_input_unit
    COMMAND $<TARGET_FILE:test_ui_input>)
