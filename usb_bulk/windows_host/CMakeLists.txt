cmake_minimum_required(VERSION 3.15)
project(usb_bulk_host CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../shared/protocol/include
)

set(SOURCES
    src/main.cpp
    src/usb/winusb_device.cpp
)

add_executable(usb_bulk_host ${SOURCES})
target_link_libraries(usb_bulk_host PRIVATE setupapi winusb bcrypt)
