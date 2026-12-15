cmake_minimum_required(VERSION 3.15)
project(FishFeedingGame VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# --- Raylib：透過 FetchContent 自動下載，不依賴系統安裝 ---
include(FetchContent)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

# --- 遊戲主程式 ---
add_executable(fish_game
    src/main.c
    src/game.c
    src/entity.c
    src/physics.c
    src/renderer.c
    src/audio.c
)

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
