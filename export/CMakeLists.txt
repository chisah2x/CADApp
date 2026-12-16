add_library(Export SHARED
    src/Export.cpp
)

target_include_directories(Export
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

set_target_properties(Export PROPERTIES
    DEFINE_SYMBOL EXPORT_BUILD
)