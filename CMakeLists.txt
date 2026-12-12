cmake_minimum_required(VERSION 3.20)
project(lab5 LANGUAGES CXX)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)

find_package(Threads REQUIRED)
find_library(UUID_LIBRARY uuid REQUIRED)
find_path(EV_INCLUDE_DIR ev.h REQUIRED)
find_library(EV_LIBRARY NAMES ev REQUIRED)
find_path(AMQPCPP_INCLUDE_DIR amqpcpp.h REQUIRED)
find_library(AMQPCPP_LIBRARY NAMES amqpcpp REQUIRED)

add_library(amqpcpp UNKNOWN IMPORTED)
set_target_properties(amqpcpp PROPERTIES
    IMPORTED_LOCATION "${AMQPCPP_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${AMQPCPP_INCLUDE_DIR}"
)

add_library(CONSOLE_LIB STATIC beautiful_console/console.cpp)
target_include_directories(CONSOLE_LIB PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(CONSOLE_LIB PUBLIC Threads::Threads)

add_library(lab5_ev_loop STATIC asyncio/asyncio.cpp)
target_include_directories(lab5_ev_loop PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${EV_INCLUDE_DIR}
)
target_link_libraries(lab5_ev_loop PUBLIC ${EV_LIBRARY} Threads::Threads CONSOLE_LIB)


add_library(lab5_rabbitmq STATIC rabbitmq/src/rabbitmq.cpp)
target_link_libraries(lab5_rabbitmq PRIVATE nlohmann_json::nlohmann_json)
add_library(lab5_core STATIC
    phone/src/phone.cpp
    phone/src/repository/phone_repository.cpp
    phone/src/states/blocked_state.cpp
    phone/src/states/idle.cpp
    phone/src/states/calling_state.cpp
    phone/src/states/ringing_state.cpp
    phone/src/states/talikng_state.cpp
)
add_library(lab5_app STATIC application/src/application.cpp)
target_include_directories(lab5_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${AMQPCPP_INCLUDE_DIR}
    ${EV_INCLUDE_DIR}
)
target_link_libraries(lab5_core PUBLIC
    CONSOLE_LIB
    lab5_ev_loop
    amqpcpp
    nlohmann_json::nlohmann_json
    Threads::Threads
    ${UUID_LIBRARY}
    lab5_rabbitmq
)

target_include_directories(lab5_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lab5_app PUBLIC lab5_core CONSOLE_LIB lab5_ev_loop lab5_rabbitmq)

add_executable(lab5 main.cpp)
target_include_directories(lab5 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lab5 PRIVATE lab5_app)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(CONSOLE_LIB PRIVATE DEBUG)
    target_compile_definitions(lab5_ev_loop PRIVATE DEBUG)
    target_compile_definitions(lab5_core PRIVATE DEBUG)
    target_compile_definitions(lab5 PRIVATE DEBUG)
    target_compile_definitions(lab5_app PRIVATE DEBUG)
    target_compile_options(CONSOLE_LIB PRIVATE -g3 -O0 -fno-omit-frame-pointer)
    target_compile_options(lab5_ev_loop PRIVATE -g3 -O0 -fno-omit-frame-pointer)
    target_compile_options(lab5_core PRIVATE -g3 -O0 -fno-omit-frame-pointer)
    target_compile_options(lab5 PRIVATE -g3 -O0 -fno-omit-frame-pointer)
    target_compile_options(lab5_app PRIVATE -g3 -O0 -fno-omit-frame-pointer)
endif()
