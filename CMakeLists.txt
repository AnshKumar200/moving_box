cmake_minimum_required(VERSION 3.16)
project(MovingSquares CXX)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -O2)

find_package(raylib QUIET)
if (NOT raylib_FOUND)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(RAYLIB REQUIRED raylib)
endif()

add_executable(server
    server/main.cpp
    server/Server.cpp
)

add_executable(client
    client/main.cpp
    client/Client.cpp
    client/Game.cpp
)

if (raylib_FOUND)
    target_link_libraries(client PRIVATE raylib)
else()
    target_include_directories(client PRIVATE ${RAYLIB_INCLUDE_DIRS})
    target_link_libraries(client PRIVATE ${RAYLIB_LIBRARIES})
endif()

if (UNIX AND NOT APPLE)
    target_link_libraries(client PRIVATE m pthread dl)
endif()
