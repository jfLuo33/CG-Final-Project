cmake_minimum_required(VERSION 3.20)
project(EastCampus LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
include(FetchContent)
find_package(OpenGL REQUIRED)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

function(campus_dependency name archive url)
    if(EXISTS "${PROJECT_SOURCE_DIR}/downloads/${archive}")
        set(url "${PROJECT_SOURCE_DIR}/downloads/${archive}")
    endif()
    FetchContent_Declare(${name} URL "${url}" ${ARGN})
endfunction()
campus_dependency(glfw glfw-3.3.8.zip https://codeload.github.com/glfw/glfw/zip/refs/tags/3.3.8
    URL_HASH SHA256=4D025083CC4A3DD1F91AB9B9BA4F5807193823E565A5BCF4BE202669D9911EA6)
campus_dependency(imgui imgui-1.90.4.zip https://codeload.github.com/ocornut/imgui/zip/refs/tags/v1.90.4
    URL_HASH SHA256=C6B91FF89ECDEF2EF568A2EDA87D3D9F5421C619A2CDFA9836752EE84AABAF2B)
campus_dependency(glm glm-0.9.9.8.zip https://codeload.github.com/g-truc/glm/zip/refs/tags/0.9.9.8
    URL_HASH SHA256=4605259C22FEADF35388C027F07B345AD3AA3B12631A5A316347F7566C6F1839
    SOURCE_SUBDIR glm-headers-only)
FetchContent_MakeAvailable(glfw imgui glm)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS data/buildings.csv data/halls.csv)
file(READ data/buildings.csv CAMPUS_INVENTORY)
file(READ data/halls.csv CAMPUS_HALLS)
configure_file(src/inventory.in.hpp inventory.hpp @ONLY)
add_executable(Campus src/main.cpp src/scene.cpp src/renderer.cpp src/hud.cpp
    ${glfw_SOURCE_DIR}/deps/glad_gl.c
    ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(Campus PRIVATE ${CMAKE_CURRENT_BINARY_DIR} ${glfw_SOURCE_DIR}/deps
    ${glm_SOURCE_DIR} ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends ${PROJECT_SOURCE_DIR}/src)
# Mesh/texture iterations may not relink Campus. Always sync the asset directory.
add_custom_target(campus_assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:Campus>/assets"
    VERBATIM)
add_dependencies(Campus campus_assets)
target_link_libraries(Campus PRIVATE glfw OpenGL::GL)
if(MSVC)
    target_compile_options(Campus PRIVATE /utf-8 /MP)
    target_link_options(Campus PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
endif()
enable_testing()
add_test(NAME campus_check COMMAND Campus --check)
