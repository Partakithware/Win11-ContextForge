cmake_minimum_required(VERSION 3.25)
project(ContextForge LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(imgui CONFIG REQUIRED)

add_executable(ContextForge WIN32
    src/main.cpp
    src/Model.h
    src/Registry.h)

target_compile_definitions(ContextForge PRIVATE UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
target_link_libraries(ContextForge PRIVATE imgui::imgui d3d11 dxgi dwmapi shlwapi comdlg32 shell32 advapi32)

if(MSVC)
    target_compile_options(ContextForge PRIVATE /utf-8 /W3)
endif()
