cmake_minimum_required(VERSION 3.20)
project(AudioStudio LANGUAGES C CXX)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

foreach(option SDL_SHARED SDL_TEST_LIBRARY SDL_TESTS SDL_EXAMPLES SDL_INSTALL
               SDL_AUDIO SDL_JOYSTICK SDL_HAPTIC SDL_HIDAPI SDL_SENSOR SDL_CAMERA SDL_POWER
               SDL_RENDER_GPU)
    set(${option} OFF CACHE BOOL "Disabled for Audio Studio GUI-only SDL build" FORCE)
endforeach()
set(SDL_STATIC ON CACHE BOOL "Build SDL statically" FORCE)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/sdl/CMakeLists.txt")
    message(FATAL_ERROR "Pinned SDL3 source missing. Run: python scripts/bootstrap.py sdl")
endif()
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui.cpp")
    message(FATAL_ERROR "Pinned Dear ImGui source missing. Run: python scripts/bootstrap.py imgui")
endif()
add_subdirectory(third_party/sdl EXCLUDE_FROM_ALL)

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
add_library(imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_sdlrenderer3.cpp"
)
target_include_directories(imgui PUBLIC "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
target_link_libraries(imgui PUBLIC SDL3::SDL3-static)

add_executable(audio_studio apps/studio/main.cpp)
target_compile_definitions(audio_studio PRIVATE SDL_MAIN_HANDLED)
target_link_libraries(audio_studio PRIVATE imgui SDL3::SDL3-static)
target_compile_features(audio_studio PRIVATE cxx_std_20)
if(MSVC)
    target_compile_options(audio_studio PRIVATE /W4 /permissive-)
else()
    target_compile_options(audio_studio PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME gui_headless_smoke COMMAND audio_studio --self-test)
set_tests_properties(gui_headless_smoke PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software"
    TIMEOUT 30
)
