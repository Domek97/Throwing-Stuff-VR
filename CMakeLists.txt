# It's recommended to set a minimum CMake version.
# If you use CMake features from higher versions, update this to match.
cmake_minimum_required(VERSION 3.25)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Set your project name. This will be the name of your SKSE .dll file.
project(ThrowingStuffVR VERSION 2.0.1 LANGUAGES CXX)

set(THROWINGSTUFFVR_DEPLOY_ROOT "" CACHE PATH
    "Optional mod root to receive SKSE/Plugins/ThrowingStuffVR.dll and its PDB")

# Setup your SKSE plugin as an SKSE plugin!
find_package(CommonLibSSE CONFIG REQUIRED)
add_commonlibsse_plugin(${PROJECT_NAME}
    SOURCES
        plugin.cpp
        Source/BombHandler.cpp
        Source/Config.cpp
        Source/Events.cpp
        Source/Functions.cpp
)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_compile_options(${PROJECT_NAME} PRIVATE
    /utf-8
    "$<$<CONFIG:Release>:/Zi>"
)
target_link_options(${PROJECT_NAME} PRIVATE
    "$<$<CONFIG:Release>:/DEBUG:FULL>"
)
target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Include"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)
target_precompile_headers(${PROJECT_NAME} PRIVATE PCH.h)

if(THROWINGSTUFFVR_DEPLOY_ROOT)
    set(DLL_FOLDER "${THROWINGSTUFFVR_DEPLOY_ROOT}/SKSE/Plugins")
    message(STATUS "Deploying SKSE plugin artifacts to: ${DLL_FOLDER}")
    add_custom_command(
        TARGET "${PROJECT_NAME}"
        POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${DLL_FOLDER}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:${PROJECT_NAME}>" "${DLL_FOLDER}/$<TARGET_FILE_NAME:${PROJECT_NAME}>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_PDB_FILE:${PROJECT_NAME}>" "${DLL_FOLDER}/$<TARGET_PDB_FILE_NAME:${PROJECT_NAME}>"
        VERBATIM
    )
endif()
