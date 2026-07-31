cmake_minimum_required(VERSION 3.16)
project(PseudoBatchingDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)

pkg_check_modules(ALLEGRO REQUIRED
    allegro-5
    allegro_main-5
    allegro_primitives-5
    allegro_font-5
    allegro_ttf-5
    allegro_image-5
)

add_executable(pseudo_batching_demo
    src/main.cpp
    src/TextureAtlas.cpp
    src/SpriteBatcher.cpp
)

target_include_directories(pseudo_batching_demo PRIVATE
    include
    ${ALLEGRO_INCLUDE_DIRS}
)

target_link_libraries(pseudo_batching_demo PRIVATE
    ${ALLEGRO_LIBRARIES}
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(pseudo_batching_demo PRIVATE -Wall -Wextra -O2)
endif()