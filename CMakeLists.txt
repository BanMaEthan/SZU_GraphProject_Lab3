cmake_minimum_required(VERSION 3.20)
project(ExplorationIK LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_library(stb_image INTERFACE)
target_include_directories(stb_image INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/external/stb)

file(GLOB_RECURSE SRC_FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
)
list(FILTER SRC_FILES EXCLUDE REGEX ".*src/render/Shader\\.cpp$")
list(APPEND SRC_FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/game/IKSolver.cpp)

add_executable(ExplorationIK ${SRC_FILES})
target_include_directories(ExplorationIK PRIVATE src src/render src/math src/proc src/game external/stb)
find_package(X11 REQUIRED)
target_link_libraries(ExplorationIK PRIVATE X11::X11 GL GLX)

if(UNIX)
endif()

install(DIRECTORY shaders DESTINATION .)
