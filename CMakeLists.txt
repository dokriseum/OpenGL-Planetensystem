cmake_minimum_required(VERSION 3.10)
project(Planetensystem CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(${CMAKE_PROJECT_NAME}
  src/cpp/main.cpp
  src/cpp/Applikation.cpp
  src/cpp/Universumskoerper.cpp
  src/cpp/Ephemeriden.cpp
  src/cpp/Geometrie.cpp
  src/cpp/shader.cpp
  src/cpp/texture.cpp
  src/cpp/bibliotheken.cpp
)
if(MSVC)
  target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE /W3)
else()
  target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE -Wall -Wextra)
endif()

set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED)

# GLFW (Fenster, Eingabe) und GLM (Mathematik) liegen in lib/.
# Als OpenGL-Loader dient glad aus lib/glfw/deps (header-only, OpenGL 3.3).
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(lib/glfw EXCLUDE_FROM_ALL)
# GLM ist rein header-basiert. Kein add_subdirectory, denn dessen CMakeLists.txt
# verlangt CMake < 3.5 und wird von CMake 4 abgelehnt.

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OpenGL::GL glfw)

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/include/asset.hpp.in
  ${CMAKE_CURRENT_BINARY_DIR}/include/asset.hpp
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_BINARY_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/lib/glfw/deps
  ${CMAKE_CURRENT_SOURCE_DIR}/lib/glm
)
