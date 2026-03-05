cmake_minimum_required(VERSION 3.23)

project(GaijinClient)

add_executable(client_app
        src/main.cpp
)

target_link_libraries(client_app PRIVATE
        proto_request
        Boost::boost
        Boost::system
)