add_library(PMI SHARED
    src/PMI.cpp
)

target_include_directories(PMI
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

set_target_properties(PMI PROPERTIES
    DEFINE_SYMBOL PMI_BUILD
)