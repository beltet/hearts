# Engine tests: pure logic, no window required.
add_executable(test_core test_core.cpp)
target_link_libraries(test_core PRIVATE hearts_core Qt6::Core Qt6::Test)
add_test(NAME core COMMAND test_core)

# Set QT_QPA_PLATFORM=offscreen so no display is needed even though these
# tests do not create a QApplication.
set_tests_properties(core PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")