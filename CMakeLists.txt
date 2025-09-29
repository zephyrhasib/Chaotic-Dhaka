cmake_minimum_required(VERSION 3.31)
project(dhaka_city_problem)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_OSX_ARCHITECTURES "arm64")

add_executable(dhaka_city_problem main.cpp libs/stb_image.h
        libs/miniaudio.h
        scenes/intro.cpp
        scenes/intro.h
        scenes/traffic.cpp
        scenes/traffic.h
        scenes/pollution.cpp
        scenes/pollution.h
        scenes/greenspace.cpp
        scenes/greenspace.h
        scenes/overcrowding.cpp
        scenes/overcrowding.h
        scenes/outro.cpp
        scenes/outro.h
        libs/image_loader.cpp
)
target_link_libraries(dhaka_city_problem
    "-framework OpenGL"
        "-framework GLUT"
)
