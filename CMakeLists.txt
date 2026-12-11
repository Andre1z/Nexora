cmake_minimum_required(VERSION 3.20)
project(Nexora VERSION 1.0.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Dear ImGui (se descarga automáticamente) ---------------------------------
include(FetchContent)
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.9b
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC d3d11 dxgi d3dcompiler dwmapi)

# --- Nexora ------------------------------------------------------------------
add_executable(Nexora WIN32
    src/main.cpp
    src/AppConfig.cpp
    src/IconCache.cpp
    src/LauncherUI.cpp
    assets/nexora.rc)  # icono e información de versión
target_compile_definitions(Nexora PRIVATE UNICODE _UNICODE NOMINMAX)
target_link_libraries(Nexora PRIVATE imgui comdlg32 shell32 ole32 uuid gdi32 user32)

if(MINGW)
    # Ejecutable autónomo: no necesita las DLL de MinGW al lado.
    target_link_options(Nexora PRIVATE -static)
endif()
