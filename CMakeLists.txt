cmake_minimum_required(VERSION 3.15)

cmake_policy(SET CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

project(CADApp LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "CADApp uses the Windows API and can only be built on Windows.")
endif()

if(NOT MSVC)
    message(FATAL_ERROR "CADApp's PMI DLL interface requires the MSVC compiler and ABI.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Put the executable and both runtime DLLs in one directory. CADApp loads
# Export.dll by absolute path next to the executable and Windows finds PMI.dll
# there when starting the application.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")

add_compile_options(/W4 /permissive-)

add_subdirectory(geometry)
add_subdirectory(pmi)
add_subdirectory(export)

add_executable(CADApp src/main.cpp)
target_include_directories(CADApp PRIVATE export/include)
target_link_libraries(CADApp PRIVATE Geometry PMI)