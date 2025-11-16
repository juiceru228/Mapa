cmake_minimum_required(VERSION 3.5)

project(PriMa)

find_package(VTK REQUIRED)
find_package(OpenGL REQUIRED)
include(${VTK_USE_FILE})
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2")
add_executable(PriMa main.cpp)
add_executable(PriMa_Colored main_col.cpp)
target_link_libraries(PriMa ${VTK_LIBRARIES})
target_link_libraries(PriMa_Colored ${VTK_LIBRARIES})

