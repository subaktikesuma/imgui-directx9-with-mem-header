cmake_minimum_required(VERSION 3.15)
project(DxWinMem VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Header-only library interface
add_library(DxWinMem INTERFACE)

target_include_directories(DxWinMem INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# ImGui library
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui)
add_library(ImGui STATIC
    ${IMGUI_DIR}/src/imgui.cpp
    ${IMGUI_DIR}/src/imgui_demo.cpp
    ${IMGUI_DIR}/src/imgui_draw.cpp
    ${IMGUI_DIR}/src/imgui_tables.cpp
    ${IMGUI_DIR}/src/imgui_widgets.cpp
    ${IMGUI_DIR}/src/imgui_impl_dx9.cpp
    ${IMGUI_DIR}/src/imgui_impl_win32.cpp
)

target_include_directories(ImGui PUBLIC ${IMGUI_DIR}/include)

# Find DirectX 9 SDK
# Usually in Windows SDK or standalone DirectX SDK
find_path(D3D9_INCLUDE_DIR d3d9.h
    PATHS
    "$ENV{DXSDK_DIR}/Include"
    "$ENV{ProgramFiles\(x86\)}/Windows Kits/10/Include/*/um"
)

find_library(D3D9_LIBRARY d3d9
    PATHS
    "$ENV{DXSDK_DIR}/Lib/x64"
    "$ENV{ProgramFiles\(x86\)}/Windows Kits/10/Lib/*/um/x64"
)

# Main executable
add_executable(DxWinMemApp WIN32 src/main.cpp)

target_link_libraries(DxWinMemApp PRIVATE 
    DxWinMem 
    ImGui
    d3d9
    dwmapi
)

target_include_directories(DxWinMemApp PRIVATE ${IMGUI_DIR}/include)

# Example executable (optional)
option(BUILD_EXAMPLES "Build example executables" OFF)

if(BUILD_EXAMPLES)
    add_executable(DxWinMemExample src/example.cpp)
    target_link_libraries(DxWinMemExample PRIVATE DxWinMem)
endif()

# Installation
include(GNUInstallDirs)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(TARGETS DxWinMem
    EXPORT DxWinMemTargets
)

install(EXPORT DxWinMemTargets
    FILE DxWinMemTargets.cmake
    NAMESPACE DxWinMem::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/DxWinMem
)
