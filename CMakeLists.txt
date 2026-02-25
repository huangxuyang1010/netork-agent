cmake_minimum_required(VERSION 3.20)
project(network_client)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)

FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG        v3.10.5
)
set(nlohmann_json_SKIP_GIT_INSTALL ON)
FetchContent_MakeAvailable(nlohmann_json)

FetchContent_Declare(
  cpr
  GIT_REPOSITORY https://github.com/libcpr/cpr.git
  GIT_TAG        1.10.5
)
FetchContent_MakeAvailable(cpr)

# Main library
add_library(network_client STATIC
    network_client.h
    network_client.cpp
)

target_include_directories(network_client PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${nlohmann_json_INCLUDE_DIRS}
)

target_link_libraries(network_client PRIVATE
    cpr::cpr
    nlohmann_json::nlohmann_json
    pthread
)

# Main executable
add_executable(netork_agent
    main.cpp
)

target_link_libraries(netork_agent
    PRIVATE
    network_client
)

target_include_directories(netork_agent PRIVATE
    ${nlohmann_json_SOURCE_DIR}/single_include
)
