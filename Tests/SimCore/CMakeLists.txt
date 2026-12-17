add_executable(hyde_tests
    HydeSimTests.cpp
)
target_link_libraries(hyde_tests PRIVATE HydeSimCore)
target_compile_options(hyde_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(hyde_cli
    HydeCli.cpp
)
target_link_libraries(hyde_cli PRIVATE HydeSimCore)
target_compile_options(hyde_cli PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_test(NAME HydeSimCoreAllTests COMMAND hyde_tests)
