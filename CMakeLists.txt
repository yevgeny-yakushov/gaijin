cmake_minimum_required(VERSION 3.23)
project(Gaijin)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Boost CONFIG REQUIRED)
find_package(protobuf CONFIG REQUIRED)

# ----- Protobuf generation -----
set(PROTO_DIR       ${CMAKE_SOURCE_DIR}/proto)
set(PROTO_GEN_DIR   ${CMAKE_BINARY_DIR}/proto)
file(MAKE_DIRECTORY ${PROTO_GEN_DIR})

set(PROTO_FILES
    ${PROTO_DIR}/request.proto
)

add_library(proto_request STATIC)
target_link_libraries(proto_request PUBLIC protobuf::libprotobuf)
target_include_directories(proto_request PUBLIC ${PROTO_GEN_DIR})

foreach(proto ${PROTO_FILES})
    get_filename_component(name ${proto} NAME_WE)
    set(pb_cc ${PROTO_GEN_DIR}/${name}.pb.cc)
    set(pb_h  ${PROTO_GEN_DIR}/${name}.pb.h)

    add_custom_command(
            OUTPUT ${pb_cc} ${pb_h}
            COMMAND $<TARGET_FILE:protobuf::protoc>
            --proto_path=${PROTO_DIR}
            --cpp_out=${PROTO_GEN_DIR}
            ${proto}
            DEPENDS ${proto} protobuf::protoc
            COMMENT "Generating protobuf: ${name}"
            VERBATIM
    )

    target_sources(proto_request PRIVATE ${pb_cc} ${pb_h})
endforeach()

set_target_properties(proto_request PROPERTIES
        POSITION_INDEPENDENT_CODE ON
)

add_subdirectory(client)
add_subdirectory(server)
