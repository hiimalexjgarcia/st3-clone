cmake_minimum_required(VERSION 3.16)
project(st3_clone C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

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

target_compile_options(st3play PRIVATE
    "$<$<C_COMPILER_ID:MSVC>:/FI${CMAKE_CURRENT_SOURCE_DIR}/src/engine/st3_mixer_hooks.h>"
    "$<$<NOT:$<C_COMPILER_ID:MSVC>>:SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/src/engine/st3_mixer_hooks.h\">"
    -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare
)

add_library(st3_doc STATIC
    src/engine/st3_doc.c
)

target_include_directories(st3_doc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(st3_doc PRIVATE -Wall -Wextra -Wpedantic)

add_executable(st3-clone
    src/app/main.c
    src/app/ui_grid.c
    src/app/ui_state.c
    src/app/ui_browser.c
    src/app/ui_config.c
    src/app/ui_render.c
    src/app/ui_input.c
    src/engine/st3_engine.c
    src/engine/st3_audio_sdl.c
)

target_include_directories(st3-clone PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/st3play
    ${SDL2_INCLUDE_DIRS}
)

add_executable(test_doc tests/test_doc.c)
target_link_libraries(test_doc PRIVATE st3_doc)
target_compile_options(test_doc PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_doc_roundtrip tests/test_doc_roundtrip.c)
target_link_libraries(test_doc_roundtrip PRIVATE st3_doc)
target_compile_options(test_doc_roundtrip PRIVATE -Wall -Wextra -Wpedantic)

add_executable(fuzz_doc tests/fuzz_doc.c)
target_link_libraries(fuzz_doc PRIVATE st3_doc)
target_compile_options(fuzz_doc PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_ui
    tests/test_ui.c
    src/app/ui_state.c
    src/app/ui_browser.c
    src/app/ui_config.c
)
target_include_directories(test_ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${SDL2_INCLUDE_DIRS}
)
target_link_libraries(test_ui PRIVATE st3_doc)
target_compile_options(test_ui PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_engine
    tests/test_engine.c
    src/engine/st3_engine.c
    src/engine/st3_audio_sdl.c
)
target_include_directories(test_engine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/st3play
    ${SDL2_INCLUDE_DIRS}
)
target_link_directories(test_engine PRIVATE ${SDL2_LIBRARY_DIRS})
target_link_libraries(test_engine PRIVATE
    st3play
    st3_doc
    ${SDL2_LIBRARIES}
    m
)
target_compile_options(test_engine PRIVATE -Wall -Wextra -Wpedantic)

option(ST3_SANITIZE "Enable ASan+UBSan" OFF)

target_compile_options(st3-clone PRIVATE -Wall -Wextra -Wpedantic)
if(ST3_SANITIZE)
  foreach(_tgt st3play st3_doc st3-clone test_doc test_doc_roundtrip fuzz_doc test_ui test_engine)
    target_compile_options(${_tgt} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(${_tgt} PRIVATE -fsanitize=address,undefined)
  endforeach()
endif()

target_link_directories(st3-clone PRIVATE ${SDL2_LIBRARY_DIRS})

target_link_libraries(st3-clone PRIVATE
    st3play
    st3_doc
    ${SDL2_LIBRARIES}
    m
)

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
