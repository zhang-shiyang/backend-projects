cmake_minimum_required(VERSION 3.10)
project(rpc_framework LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra)

find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(JSONCPP REQUIRED jsoncpp)

# Muduo search paths (supports /usr/local or custom -DMUDUO_ROOT=...)
set(MUDUO_ROOT "/usr/local" CACHE PATH "Muduo installation prefix")
find_path(MUDUO_INCLUDE_DIR muduo/net/TcpServer.h
    PATHS ${MUDUO_ROOT}/include /usr/local/include /usr/include
)
find_library(MUDUO_NET_LIB muduo_net
    PATHS ${MUDUO_ROOT}/lib /usr/local/lib /usr/lib
)
find_library(MUDUO_BASE_LIB muduo_base
    PATHS ${MUDUO_ROOT}/lib /usr/local/lib /usr/lib
)

if(NOT MUDUO_INCLUDE_DIR OR NOT MUDUO_NET_LIB OR NOT MUDUO_BASE_LIB)
    message(FATAL_ERROR "Muduo not found! Install muduo to /usr/local or pass -DMUDUO_ROOT=<path>.")
endif()

add_library(rpc_core INTERFACE)
target_include_directories(rpc_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${MUDUO_INCLUDE_DIR}
    ${JSONCPP_INCLUDE_DIRS}
)
target_link_libraries(rpc_core INTERFACE
    ${MUDUO_NET_LIB}
    ${MUDUO_BASE_LIB}
    ${JSONCPP_LIBRARIES}
    Threads::Threads
)

option(RPC_BUILD_EXAMPLES "Build RPC examples" ON)
if(RPC_BUILD_EXAMPLES)
    # 1. Direct RPC example
    add_executable(direct_rpc_server examples/direct_rpc/server.cpp)
    target_link_libraries(direct_rpc_server PRIVATE rpc_core)

    add_executable(direct_rpc_client examples/direct_rpc/client.cpp)
    target_link_libraries(direct_rpc_client PRIVATE rpc_core)

    # 2. Registry + Discovery RPC example
    add_executable(registry_server examples/registry_rpc/registry_server.cpp)
    target_link_libraries(registry_server PRIVATE rpc_core)

    add_executable(registry_rpc_server examples/registry_rpc/rpc_server.cpp)
    target_link_libraries(registry_rpc_server PRIVATE rpc_core)

    add_executable(registry_rpc_client examples/registry_rpc/rpc_client.cpp)
    target_link_libraries(registry_rpc_client PRIVATE rpc_core)

    # 3. Pub/Sub example
    add_executable(topic_broker_server examples/pubsub/broker_server.cpp)
    target_link_libraries(topic_broker_server PRIVATE rpc_core)

    add_executable(topic_publisher examples/pubsub/publisher.cpp)
    target_link_libraries(topic_publisher PRIVATE rpc_core)

    add_executable(topic_subscriber examples/pubsub/subscriber.cpp)
    target_link_libraries(topic_subscriber PRIVATE rpc_core)
endif()

option(RPC_BUILD_TESTS "Build RPC unit and integration tests" ON)
if(RPC_BUILD_TESTS)
    add_executable(phase2_test tests/phase2_test.cpp)
    target_link_libraries(phase2_test PRIVATE rpc_core)

    add_executable(phase3_test tests/phase3_test.cpp)
    target_link_libraries(phase3_test PRIVATE rpc_core)
endif()

option(RPC_BUILD_BENCHMARKS "Build RPC benchmarks" ON)
if(RPC_BUILD_BENCHMARKS)
    add_executable(rpc_bench benchmarks/rpc_bench.cpp)
    target_link_libraries(rpc_bench PRIVATE rpc_core)
endif()

option(RPC_BUILD_APPS "Build applications on top of RPC" ON)
if(RPC_BUILD_APPS)
    add_executable(config_server apps/config_center/config_server.cpp)
    target_link_libraries(config_server PRIVATE rpc_core)

    add_executable(config_cli apps/config_center/config_cli.cpp)
    target_link_libraries(config_cli PRIVATE rpc_core)

    add_executable(config_center_test apps/config_center/config_center_test.cpp)
    target_link_libraries(config_center_test PRIVATE rpc_core)

    add_executable(config_web_gateway apps/config_center/config_web_gateway.cpp)
    target_link_libraries(config_web_gateway PRIVATE rpc_core)
endif()
