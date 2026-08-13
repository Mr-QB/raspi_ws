cmake_minimum_required(VERSION 3.10)
project(usb_bulk_gadget CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../shared/protocol/include
)

set(SOURCES
    src/main.cpp
    src/usb/ffs_device.cpp
    src/camera/stream_source.cpp
)

add_executable(usb_bulk_gadget ${SOURCES})
target_link_libraries(usb_bulk_gadget PRIVATE pthread)
