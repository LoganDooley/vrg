add_executable(vrg_tests main.cpp)
target_link_libraries(vrg_tests PRIVATE vrg::vrg)
add_test(NAME vrg_tests COMMAND vrg_tests)