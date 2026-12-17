cmake_minimum_required(VERSION 3.10...3.50)
project(public_engine)
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(cmake -DENABLE_CPP20_MODULE ON) # ?
find_package(glfw3 REQUIRED)
find_package(Vulkan REQUIRED)
find_package(Vulkan COMPONENTS volk)
# find_package(VulkanMemoryAllocator CONFIG REQUIRED)
# find_package(VulkanHeaders CONFIG)
add_executable(public_engine
includes/imgui/imgui_demo.cpp
includes/imgui/imgui_draw.cpp
includes/imgui/imgui_tables.cpp
includes/imgui/imgui_widgets.cpp
includes/imgui/imgui.cpp
#
src/main.cpp
src/core/editor.cpp
src/core/glfw.cpp
src/core/vulkan.cpp
)
target_include_directories(public_engine PRIVATE
${CMAKE_SOURCE_DIR}/src
${CMAKE_SOURCE_DIR}/src/core
${CMAKE_SOURCE_DIR}/includes
${CMAKE_SOURCE_DIR}/includes/imgui
${CMAKE_SOURCE_DIR}/includes/imgui/backends
# ${CMAKE_SOURCE_DIR}/includes/vma
)
target_compile_options(public_engine PRIVATE
-O3
-g3
)
target_link_libraries(public_engine PRIVATE
Vulkan::Vulkan
# Vulkan::Headers
# GPUOpen::VulkanMemoryAllocator
# volk::volk
glfw
)