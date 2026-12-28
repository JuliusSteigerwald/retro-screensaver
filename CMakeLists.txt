cmake_minimum_required(VERSION 3.16)
project(3d-maze LANGUAGES CXX)

# Cross-platform build for the SDL2 standalone app (all OSes) and the
# X11/GLX xscreensaver hack (Linux/Unix only). The plain Makefile remains
# the primary Linux dev build; this file exists so Windows/macOS and CI
# can build the project too.

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/W4)
  # fopen/strcpy deprecation warnings are noise for this project
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra)
endif()

# Engine sources shared by every frontend (toolkit-agnostic).
set(ENGINE_SOURCES
  src/app.cpp
  src/camera.cpp
  src/glutil.cpp
  src/maze.cpp
  src/minimap.cpp
  src/postfx.cpp
  src/renderer.cpp
  src/text.cpp
  src/texture.cpp
)
if(WIN32)
  # Runtime GL core-function loader (opengl32.dll only exports GL 1.1).
  list(APPEND ENGINE_SOURCES src/glload.cpp)
endif()

find_package(PNG REQUIRED)

# --- SDL2 standalone app (all platforms) ---
find_package(SDL2 REQUIRED)
add_executable(screensaver src/main.cpp ${ENGINE_SOURCES})
target_include_directories(screensaver PRIVATE src)
if(TARGET SDL2::SDL2)
  target_link_libraries(screensaver PRIVATE SDL2::SDL2)
else()
  target_include_directories(screensaver PRIVATE ${SDL2_INCLUDE_DIRS})
  target_link_libraries(screensaver PRIVATE ${SDL2_LIBRARIES})
endif()
target_link_libraries(screensaver PRIVATE PNG::PNG)
if(WIN32)
  target_link_libraries(screensaver PRIVATE opengl32)
elseif(APPLE)
  target_link_libraries(screensaver PRIVATE "-framework OpenGL")
else()
  target_link_libraries(screensaver PRIVATE GL)
endif()

# --- X11/GLX xscreensaver hack (Linux/Unix only) ---
if(UNIX AND NOT APPLE)
  find_package(X11 REQUIRED)
  add_executable(maze-xscreensaver src/xmain.cpp ${ENGINE_SOURCES})
  target_include_directories(maze-xscreensaver PRIVATE src ${X11_INCLUDE_DIR})
  target_link_libraries(maze-xscreensaver PRIVATE
    ${X11_LIBRARIES} ${X11_Xrandr_LIB} GL PNG::PNG)
endif()
