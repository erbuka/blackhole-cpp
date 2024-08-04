cmake_minimum_required(VERSION 3.20)

project(BlackHole)

enable_testing()

set(GLM_ENABLE_CXX_20 ON)
add_subdirectory(vendor/glm)

add_subdirectory(vendor/glfw)
add_subdirectory(vendor/glad)
add_subdirectory(vendor/stb)
add_subdirectory(lib/json)

add_library(imgui STATIC
  vendor/imgui/imgui.cpp
  vendor/imgui/imgui_draw.cpp
  vendor/imgui/imgui_widgets.cpp
  vendor/imgui/imgui_tables.cpp
  vendor/imgui/backends/imgui_impl_glfw.cpp
  vendor/imgui/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC vendor/imgui vendor/imgui/backends)
target_link_libraries(imgui glfw glad)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SRC_FILES "src/*.cpp" "src/*.hpp")

set(CMAKE_VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:BlackHole>")
add_executable(BlackHole ${SRC_FILES})
target_link_libraries(BlackHole glfw glad glm stb imgui json)
target_include_directories(BlackHole PRIVATE src)

add_custom_command(TARGET BlackHole POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  ${CMAKE_SOURCE_DIR}/res $<TARGET_FILE_DIR:BlackHole>/res
)




