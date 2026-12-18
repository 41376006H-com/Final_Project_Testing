cmake_minimum_required(VERSION 3.15)
project(FishFeedingGame VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# --- Python3（供字型 codepoint 自動產生腳本使用）---
find_package(Python3 REQUIRED COMPONENTS Interpreter)

# --- Raylib：透過 FetchContent 自動下載，不依賴系統安裝 ---
include(FetchContent)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

# --- 字型 codepoint 自動產生（feat/art v0.3）---
# 每次建置前掃描 src/ 與 include/ 的所有非 ASCII 字元，
# 產生 include/font_codepoints.h 供 renderer.c 使用。
add_custom_command(
    OUTPUT ${CMAKE_SOURCE_DIR}/include/font_codepoints.h
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/gen_font_codepoints.py
    DEPENDS ${CMAKE_SOURCE_DIR}/tools/gen_font_codepoints.py
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "產生 font_codepoints.h（掃描原始碼中的非 ASCII 字元）"
)
add_custom_target(gen_font_codepoints DEPENDS ${CMAKE_SOURCE_DIR}/include/font_codepoints.h)

# --- 遊戲主程式 ---
add_executable(fish_game
    src/main.c
    src/game.c
    src/entity.c
    src/physics.c
    src/renderer.c
    src/audio.c
)
add_dependencies(fish_game gen_font_codepoints)

target_include_directories(fish_game PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(fish_game PRIVATE raylib)

# --- 執行後自動把 assets/ 複製到執行檔旁邊 ---
add_custom_command(TARGET fish_game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:fish_game>/assets
)
