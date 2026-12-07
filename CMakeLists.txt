cmake_minimum_required(VERSION 3.10)
project(RuptBot VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

option(BUILD_RUNTIME "Build RUPT runtime library" ON)
option(BUILD_COMPILER "Build RUPT→C transpiler" ON)
option(BUILD_BOT_CLI "Build RUPT Bot CLI" ON)
option(BUILD_RUNTIME_AGENT "Build Duzzter Runtime Agent" OFF)
option(BUILD_API "Build Duzzter API server" OFF)
option(BUILD_TESTS "Build tests" OFF)

include_directories(runtime/include)

# --- RUPT Runtime Library ---
if(BUILD_RUNTIME)
    add_library(rupt-runtime STATIC
        runtime/src/lexer.c
        runtime/src/parser.c
        runtime/src/eval.c
        runtime/src/env.c
        runtime/src/value.c
    )
    target_include_directories(rupt-runtime PUBLIC runtime/include)
endif()

# --- rupt CLI ---
if(BUILD_RUNTIME AND EXISTS cmd/rupt/main.c)
    add_executable(rupt cmd/rupt/main.c)
    target_link_libraries(rupt PRIVATE rupt-runtime)
    target_include_directories(rupt PRIVATE runtime/include)
endif()

# --- brick CLI ---
if(BUILD_RUNTIME AND EXISTS cmd/brick/brick.c)
    add_executable(brick cmd/brick/brick.c)
    target_link_libraries(brick PRIVATE rupt-runtime)
    target_include_directories(brick PRIVATE runtime/include)
endif()

# --- RUPT→C Transpiler ---
if(BUILD_COMPILER AND EXISTS compiler/src/ruptc.c)
    add_executable(ruptc compiler/src/ruptc.c)
    target_include_directories(ruptc PRIVATE runtime/include)
endif()

# --- RUPT Bot CLI ---
if(BUILD_BOT_CLI)
    add_executable(rupt-bot
        bot-cli/src/main.c
        bot-cli/src/core/core.c
        bot-cli/src/cmd/cmd_auth.c
        bot-cli/src/cmd/cmd_bot.c
        bot-cli/src/cmd/cmd_manage.c
        bot-cli/src/cmd/cmd_build.c
        bot-cli/src/cmd/cmd_deploy.c
        bot-cli/src/cmd/cmd_diag.c
    )
    target_include_directories(rupt-bot PRIVATE bot-cli/include runtime/include)
endif()

# --- Duzzter Runtime Agent ---
if(BUILD_RUNTIME_AGENT)
    add_executable(duzzter-agent
        runtime-agent/src/agent.cpp
        runtime-agent/src/agent_main.cpp
    )
    target_include_directories(duzzter-agent PRIVATE runtime-agent/include)
endif()

# --- Duzzter API ---
if(BUILD_API)
    add_subdirectory(api)
endif()

# --- Tests ---
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
