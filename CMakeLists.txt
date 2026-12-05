cmake_minimum_required(VERSION 3.20)
project(transport_catalogue LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Protobuf REQUIRED)

set(PROTO_SOURCES
    transport-catalogue/svg.proto
    transport-catalogue/map_renderer.proto
    transport-catalogue/transport_catalogue.proto
)

protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_SOURCES})

add_executable(transport_catalogue
    transport-catalogue/main.cpp
    transport-catalogue/domain.cpp
    transport-catalogue/geo.cpp
    transport-catalogue/json.cpp
    transport-catalogue/json_builder.cpp
    transport-catalogue/json_reader.cpp
    transport-catalogue/map_renderer.cpp
    transport-catalogue/serialization.cpp
    transport-catalogue/svg.cpp
    transport-catalogue/transport_catalogue.cpp
    transport-catalogue/transport_router.cpp
    ${PROTO_SRCS}
    ${PROTO_HDRS}
)

target_include_directories(transport_catalogue PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/transport-catalogue
    ${Protobuf_INCLUDE_DIRS}
)

target_link_libraries(transport_catalogue PRIVATE ${Protobuf_LIBRARIES})

if(NOT MSVC)
    target_compile_options(transport_catalogue PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
