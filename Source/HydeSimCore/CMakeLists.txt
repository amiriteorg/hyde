add_library(HydeSimCore STATIC
    Private/HydeRedhookSetup.cpp
    Private/HydeSimulation.cpp
    Private/HydeActions.cpp
    Private/HydeAI.cpp
    Private/HydeSerialization.cpp
)

target_include_directories(HydeSimCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Public
)

target_compile_options(HydeSimCore PRIVATE
    -Wall -Wextra -Wpedantic -Werror
)
