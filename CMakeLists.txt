cmake_minimum_required(VERSION 3.16)
project(Falcon.Broadcaster VERSION 1.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

include(FetchContent)

# the network library lives in the Falcon repository and builds Falcon.Protocol next to it
FetchContent_Declare(
    falcon
    GIT_REPOSITORY https://github.com/Falcon-MC/Falcon.git
    GIT_TAG 89270cf6cac96ee6162dc7204a0baaa8bc00160d
    GIT_PROGRESS TRUE
    SOURCE_SUBDIR Falcon.Network
)
FetchContent_MakeAvailable(falcon)

file(GLOB_RECURSE FALCON_BROADCASTER_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM FALCON_BROADCASTER_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

add_library(BroadcasterCore STATIC ${FALCON_BROADCASTER_SOURCES})
target_include_directories(BroadcasterCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
# reuse the pinned login verifier without linking the Falcon server
target_sources(BroadcasterCore PRIVATE
    "${falcon_SOURCE_DIR}/Falcon.Server/src/Core/Net/HttpsClient.cpp"
    "${falcon_SOURCE_DIR}/Falcon.Server/src/Core/Net/NetStream.cpp"
    "${falcon_SOURCE_DIR}/Falcon.Server/src/Core/Net/NetUri.cpp"
    "${falcon_SOURCE_DIR}/Falcon.Server/src/Network/AuthKeyProvider.cpp"
    "${falcon_SOURCE_DIR}/Falcon.Server/src/Network/LoginChainVerifier.cpp")
target_include_directories(BroadcasterCore PRIVATE "${falcon_SOURCE_DIR}/Falcon.Server/include")
target_link_libraries(BroadcasterCore PUBLIC FalconNetwork)

add_executable(FalconBroadcaster src/main.cpp)
target_link_libraries(FalconBroadcaster PRIVATE BroadcasterCore)

option(BROADCASTER_BUILD_PLUGIN "Build the native Falcon plugin" ON)
if (BROADCASTER_BUILD_PLUGIN)
    FetchContent_Declare(
        falcon_plugin_api
        GIT_REPOSITORY https://github.com/Falcon-MC/PluginAPI.git
        GIT_TAG 929f4165a593678a8ef39464acff709cf6a283dc
    )
    FetchContent_MakeAvailable(falcon_plugin_api)
    falcon_add_plugin(BroadcasterPlugin plugin/Plugin.cpp)
    target_link_libraries(BroadcasterPlugin PRIVATE BroadcasterCore)
    if (UNIX AND NOT APPLE)
        target_link_options(BroadcasterPlugin PRIVATE "-Wl,--exclude-libs,ALL")
    endif ()
    set(plugin_directory "${CMAKE_CURRENT_BINARY_DIR}/plugin/Broadcaster")
    set_target_properties(BroadcasterPlugin PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY "${plugin_directory}"
        RUNTIME_OUTPUT_DIRECTORY "${plugin_directory}")
    configure_file(plugin/plugin.json "${plugin_directory}/plugin.json" COPYONLY)
endif ()

if (WIN32)
    target_compile_definitions(BroadcasterCore PUBLIC WIN32_LEAN_AND_MEAN)
endif ()

if (WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(FalconBroadcaster PRIVATE -static -fuse-ld=lld)
endif ()
