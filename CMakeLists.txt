cmake_minimum_required(VERSION 3.10)
project(campfire)

# Add the executable target
add_executable(campfire app.cpp glad.c)

# Link necessary libraries
find_package(glfw3 REQUIRED)
find_package(assimp REQUIRED)
find_package(imgui REQUIRED)

file(GLOB IMGUI_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/dependencies/include/imgui/*.cpp")
target_sources(campfire PRIVATE ${IMGUI_SOURCES})

target_link_libraries(campfire PRIVATE glfw dl assimp imgui)

file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})
