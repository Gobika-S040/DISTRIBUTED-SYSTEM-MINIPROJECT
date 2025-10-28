cmake_minimum_required(VERSION 3.16)
project(SDG16_voting C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(sdg16_server src/server.c src/util.c)
add_executable(sdg16_client src/client.c src/util.c)

target_include_directories(sdg16_server PRIVATE include)
target_include_directories(sdg16_client PRIVATE include)

if (WIN32)
  target_link_libraries(sdg16_server PRIVATE ws2_32)
  target_link_libraries(sdg16_client PRIVATE ws2_32)
endif()
