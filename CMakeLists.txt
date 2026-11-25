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

target_compile_options(st3play PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare)

add_executable(st3-clone
    src/app/main.c
    src/engine/st3_engine.c
    src/engine/st3_audio_sdl.c
    src/engine/st3_doc.c
)

target_include_directories(st3-clone PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/st3play
    ${SDL2_INCLUDE_DIRS}
)

option(ST3_SANITIZE "Enable ASan+UBSan" OFF)

target_compile_options(st3-clone PRIVATE -Wall -Wextra -Wpedantic)
if(ST3_SANITIZE)
  target_compile_options(st3-clone PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(st3-clone PRIVATE -fsanitize=address,undefined)
  target_compile_options(st3play PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(st3play PRIVATE -fsanitize=address,undefined)
endif()

target_link_directories(st3-clone PRIVATE ${SDL2_LIBRARY_DIRS})

target_link_libraries(st3-clone PRIVATE
    st3play
    ${SDL2_LIBRARIES}
    m
)

enable_testing()
add_test(NAME smoke_render COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke_render.sh)
add_test(NAME doc_unit COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_unit.sh)
add_test(NAME fuzz_doc_smoke COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_fuzz_smoke.sh)
