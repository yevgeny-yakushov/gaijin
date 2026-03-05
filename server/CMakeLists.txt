cmake_minimum_required(VERSION 3.23)

project(GaijinServer)

add_executable(server_app
        src/main.cpp
        src/Store.cpp
        src/Server.cpp
        src/Session.cpp
)

target_link_libraries(server_app PRIVATE
        proto_request
        Boost::boost
        Boost::system
)

target_include_directories(server_app PRIVATE ${PROTO_GEN_DIR})