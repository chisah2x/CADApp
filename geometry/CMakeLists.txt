add_library(Geometry STATIC
    src/Geometry.cpp
)

target_include_directories(Geometry
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)